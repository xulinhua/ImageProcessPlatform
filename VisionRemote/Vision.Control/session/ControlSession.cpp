/**
 * @file ControlSession.cpp
 * @brief 中控台对多台被控端的收发
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "ControlSession.h"
#include "AccessTunnel.h"
#include "LinkDial.h"
#include "RemotePorts.h"
#include "RemoteCrash.h"
#include "RemoteLog.h"

#include <windows.h>

namespace Vision {

ControlSession::ControlSession()
    : m_run(false)
    , m_listening(false)
    , m_adaptive(true)
    , m_idleMinutes(0)
    , m_bandwidthKbps(0)
    , m_lastLocalActivity(0)
{
    RemoteCrash::checkpoint("ControlSession.ctor");
    std::string err;
    if (!m_identity.ensure("control", "RemoteMaster", &err)) {
        RemoteCrash::log(("identity.ensure fail: " + err).c_str());
    } else {
        RemoteCrash::checkpoint("ControlSession.identity_ok");
    }
}

ControlSession::~ControlSession()
{
    stop();
}

uint64_t ControlSession::nowMs() const
{
    return GetTickCount64();
}

void ControlSession::setSelfName(const std::string& name)
{
    std::string cut = name;
    const size_t limit = static_cast<size_t>(RemoteConst::kTextMax);
    if (cut.size() > limit) {
        size_t end = limit;
        while (end > 0 && (static_cast<unsigned char>(cut[end]) & 0xC0) == 0x80) {
            --end;
        }
        cut.resize(end);
    }
    std::lock_guard<std::mutex> lock(m_mu);
    m_selfName = cut;
}

void ControlSession::setAdaptive(bool on)
{
    std::lock_guard<std::mutex> lock(m_mu);
    m_adaptive = on;
}

void ControlSession::setIdleMinutes(int minutes)
{
    std::lock_guard<std::mutex> lock(m_mu);
    m_idleMinutes = minutes < 0 ? 0 : minutes;
}

void ControlSession::setBandwidthKbps(int kbps)
{
    std::lock_guard<std::mutex> lock(m_mu);
    m_bandwidthKbps = kbps < 0 ? 0 : kbps;
}

void ControlSession::setConnectOrder(const std::vector<std::string>& order)
{
    std::lock_guard<std::mutex> lock(m_mu);
    m_connectOrder = order;
}

void ControlSession::touchLocalActivity()
{
    std::lock_guard<std::mutex> lock(m_mu);
    m_lastLocalActivity = nowMs();
}

void ControlSession::disconnectIfIdle()
{
    std::lock_guard<std::mutex> lock(m_mu);
    if (m_idleMinutes <= 0 || m_lastLocalActivity == 0) {
        return;
    }
    if (nowMs() - m_lastLocalActivity < static_cast<uint64_t>(m_idleMinutes) * 60000ULL) {
        return;
    }
    const std::vector<CommPeer> peers = m_tcp.peers();
    for (size_t i = 0; i < peers.size(); ++i) {
        m_tcp.closePeer(peers[i].id);
    }
    m_lastLocalActivity = nowMs();
}

bool ControlSession::start(const std::string& host, int port, std::string* err)
{
    RemoteCrash::checkpoint("ControlSession.start");
    if (host.empty() || port <= 0 || port > 65535) {
        if (err) {
            *err = "监听地址或端口无效";
        }
        RemoteCrash::alert("ControlSession.start", err ? err->c_str() : "bad listen", true);
        return false;
    }
    bool ok = false;
    const bool ran = RemoteCrash::run("ControlSession.start", [&]() {
        stop();
        if (!m_identity.ready()) {
            m_identity.ensure("control", m_selfName.empty() ? "RemoteMaster" : m_selfName, err);
        }
        if (m_identity.ready()) {
            m_tcp.setTlsIdentity(&m_identity);
            RemoteCrash::checkpoint("ControlSession.tls_identity_set");
        } else {
            m_tcp.setTlsIdentity(nullptr);
            RemoteCrash::log("ControlSession.start: TLS identity not ready, plain TCP");
            RemoteCrash::alert("ControlSession.start", "身份还没准备好，先走明文 TCP 连接", true);
        }
        if (!m_tcp.open(host, port, err)) {
            RemoteCrash::log(err && !err->empty() ? ("listen fail: " + *err).c_str() : "listen fail");
            ok = false;
            return;
        }
        RemoteCrash::checkpoint("ControlSession.listen_ok");
        {
            std::lock_guard<std::mutex> lock(m_mu);
            m_run = true;
            m_listening = true;
            m_machines.clear();
            m_lastLocalActivity = nowMs();
        }
        m_read = std::thread(&ControlSession::readMain, this);
        m_write = std::thread(&ControlSession::writeMain, this);
        ok = true;
    });
    return ran && ok;
}

void ControlSession::stop()
{
    {
        std::lock_guard<std::mutex> lock(m_mu);
        m_run = false;
    }
    m_tcp.close();
    if (m_read.joinable()) {
        m_read.join();
    }
    if (m_write.joinable()) {
        m_write.join();
    }
    std::lock_guard<std::mutex> lock(m_mu);
    m_listening = false;
    for (size_t i = 0; i < m_machines.size(); ++i) {
        m_machines[i].tile.online = false;
        m_machines[i].tile.operating = false;
    }
}

bool ControlSession::listening() const
{
    std::lock_guard<std::mutex> lock(m_mu);
    return m_listening;
}

std::vector<ControlSession::Tile> ControlSession::tiles() const
{
    std::lock_guard<std::mutex> lock(m_mu);
    std::vector<Tile> out;
    for (size_t i = 0; i < m_machines.size(); ++i) {
        out.push_back(m_machines[i].tile);
    }
    return out;
}

void ControlSession::enqueue(Machine* machine, const CommBytes& bytes)
{
    if (bytes.empty() || !machine) {
        return;
    }
    if (machine->out.size() >= 32) {
        machine->out.erase(machine->out.begin());
    }
    machine->out.push_back(bytes);
}

int ControlSession::indexOfPeer(const std::string& peerId)
{
    for (size_t i = 0; i < m_machines.size(); ++i) {
        if (m_machines[i].tile.peerId == peerId) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

std::string ControlSession::hostOf(const std::string& remote)
{
    const size_t colon = remote.rfind(':');
    if (colon == std::string::npos || colon == 0) {
        return remote;
    }
    return remote.substr(0, colon);
}

void ControlSession::adoptHello(const std::string& peerId, const HelloMsg& hello)
{
    const int self = indexOfPeer(peerId);
    if (self < 0) {
        return;
    }
    Machine& mine = m_machines[static_cast<size_t>(self)];
    // 拼绑定键。没有设备 ID 时与 DeviceStore::keyFor 的地址分支一致
    const std::string key = hello.share == 1
        ? std::string("d:") + mine.tile.address
        : std::string("w:") + mine.tile.address + "\n" + hello.source;
    // 同一绑定键的旧连接：重连时先断开，再删掉旧条目
    std::vector<std::string> drop;
    for (size_t i = 0; i < m_machines.size(); ++i) {
        if (static_cast<int>(i) == self) {
            continue;
        }
        if (m_machines[i].tile.bindKey == key && !key.empty()) {
            if (!m_machines[i].tile.peerId.empty()) {
                drop.push_back(m_machines[i].tile.peerId);
            }
        }
    }
    for (size_t i = 0; i < drop.size(); ++i) {
        m_tcp.closePeer(drop[i]);
    }
    for (size_t i = m_machines.size(); i > 0; --i) {
        const size_t index = i - 1;
        if (m_machines[index].tile.peerId == peerId) {
            continue;
        }
        if (m_machines[index].tile.bindKey == key) {
            m_machines.erase(m_machines.begin() + static_cast<std::ptrdiff_t>(index));
        }
    }
    // 删除被挤掉的元素后重新定位本条，再写入设备信息
    const int again = indexOfPeer(peerId);
    if (again < 0) {
        return;
    }
    Machine& current = m_machines[static_cast<size_t>(again)];
    current.tile.bindKey = key;
    current.tile.name = hello.name;
    current.tile.source = hello.source;
    current.tile.share = hello.share;
    current.tile.monitor = hello.monitor;
    current.tile.title = hello.title;
    current.tile.process = hello.process;
    current.tile.deviceId = hello.deviceId;
    current.tile.monitors = hello.monitors;
    current.tile.system = hello.system;
    current.tile.forceRecord = hello.forceRecord;
    current.tile.operating = false;
    std::map<std::string, std::string>::iterator pending = m_accessCodes.find(hello.deviceId);
    if (pending != m_accessCodes.end()) {
        current.auth.method = static_cast<uint8_t>(AuthMethod::AuthMethodCode);
        current.auth.token = pending->second;
        current.auth.perms = static_cast<uint32_t>(RemotePerm::PermDefaultRequest);
        current.wantAuth = true;
        current.tile.hint = "正在核对验证码…";
        m_accessCodes.erase(pending);
    }
    std::string err;
    HelloAckMsg ack;
    ack.code = 0;
    ack.name = m_selfName;
    ack.fingerprint = m_identity.fingerprint();
    enqueue(&current, Messages::packHelloAck(ack, &err));
}

void ControlSession::requestOperate(const std::string& peerId, uint8_t method, const std::string& token)
{
    std::lock_guard<std::mutex> lock(m_mu);
    m_lastLocalActivity = nowMs();
    const int index = indexOfPeer(peerId);
    if (index < 0 || !m_machines[static_cast<size_t>(index)].tile.online) {
        return;
    }
    Machine& machine = m_machines[static_cast<size_t>(index)];
    machine.auth.method = method;
    machine.auth.challenge.clear();
    machine.authRound = 0;
    machine.authSecret.clear();
    if (method == static_cast<uint8_t>(AuthMethod::AuthMethodPassword)) {
        // 第一次只申请挑战，密码留在本机，等被控端回 salt.nonce 再算应答
        machine.authSecret = token;
        machine.auth.token.clear();
    } else {
        machine.auth.token = token;
    }
    machine.auth.perms = method == static_cast<uint8_t>(AuthMethod::AuthMethodHighest) ? static_cast<uint32_t>(RemotePerm::PermAll) : static_cast<uint32_t>(RemotePerm::PermDefaultRequest);
    machine.wantAuth = true;
    machine.tile.hint = method == static_cast<uint8_t>(AuthMethod::AuthMethodHighest) ? "最高权限申请操作…"
        : (method == static_cast<uint8_t>(AuthMethod::AuthMethodPassword) ? "正在核对密码…" : "正在申请操作…");
}

void ControlSession::pushConfig(const std::string& peerId, const ConfigMsg& cfg)
{
    std::lock_guard<std::mutex> lock(m_mu);
    const int index = indexOfPeer(peerId);
    if (index < 0 || !m_machines[static_cast<size_t>(index)].tile.online) {
        return;
    }
    Machine& machine = m_machines[static_cast<size_t>(index)];
    machine.config = cfg;
    machine.wantConfig = true;
}

void ControlSession::subscribe(const std::string& peerId, const SubscribeMsg& msg)
{
    std::lock_guard<std::mutex> lock(m_mu);
    const int index = indexOfPeer(peerId);
    if (index < 0 || !m_machines[static_cast<size_t>(index)].tile.online) {
        return;
    }
    Machine& machine = m_machines[static_cast<size_t>(index)];
    std::string err;
    enqueue(&machine, Messages::packSubscribe(msg, &err));
}

void ControlSession::releaseOperate(const std::string& peerId)
{
    std::lock_guard<std::mutex> lock(m_mu);
    const int index = indexOfPeer(peerId);
    if (index < 0) {
        return;
    }
    Machine& machine = m_machines[static_cast<size_t>(index)];
    machine.wantRelease = true;
    machine.tile.operating = false;
}

void ControlSession::sendInput(const std::string& peerId, const InputMsg& msg)
{
    std::string err;
    std::lock_guard<std::mutex> lock(m_mu);
    m_lastLocalActivity = nowMs();
    const int index = indexOfPeer(peerId);
    if (index < 0 || !m_machines[static_cast<size_t>(index)].tile.operating) {
        return;
    }
    enqueue(&m_machines[static_cast<size_t>(index)], Messages::packInput(msg, &err));
}

void ControlSession::sendSpecial(const std::string& peerId, uint8_t kind)
{
    std::string err;
    SpecialMsg msg;
    msg.kind = kind;
    std::lock_guard<std::mutex> lock(m_mu);
    const int index = indexOfPeer(peerId);
    if (index < 0 || !m_machines[static_cast<size_t>(index)].tile.operating) {
        return;
    }
    enqueue(&m_machines[static_cast<size_t>(index)], Messages::packSpecial(msg, &err));
}

std::string ControlSession::fingerprint() const
{
    return m_identity.fingerprint();
}

std::string ControlSession::peerFingerprint(const std::string& peerId) const
{
    return m_tcp.peerFingerprint(peerId);
}

void ControlSession::readMain()
{
    try {
    while (true) {
        {
            std::lock_guard<std::mutex> lock(m_mu);
            if (!m_run) {
                return;
            }
        }
        // 按当前连接表补新条目；已断开的标离线，还没有绑定键的直接删掉
        const std::vector<CommPeer> peers = m_tcp.peers();
        {
            std::lock_guard<std::mutex> lock(m_mu);
            for (size_t i = 0; i < peers.size(); ++i) {
                if (indexOfPeer(peers[i].id) < 0) {
                    Machine machine;
                    machine.tile.peerId = peers[i].id;
                    machine.tile.address = hostOf(peers[i].remote);
                    machine.tile.name = peers[i].remote;
                    machine.tile.online = true;
                    machine.tile.onlineSince = nowMs();
                    machine.lastRx = nowMs();
                    m_machines.push_back(std::move(machine));
                }
            }
            for (size_t i = m_machines.size(); i > 0; --i) {
                Machine& machine = m_machines[i - 1];
                if (machine.tile.peerId.empty()) {
                    continue;
                }
                bool live = false;
                for (size_t n = 0; n < peers.size(); ++n) {
                    if (peers[n].id == machine.tile.peerId) {
                        live = true;
                        break;
                    }
                }
                if (live) {
                    continue;
                }
                machine.tile.online = false;
                machine.tile.operating = false;
                machine.tile.peerId.clear();
                machine.frame.clear();
                if (machine.tile.bindKey.empty()) {
                    m_machines.erase(m_machines.begin() + static_cast<std::ptrdiff_t>(i - 1));
                }
            }
        }
        // 每条连接读一块。出错、超时无数据或拆帧失败就断开，条目留着
        for (size_t p = 0; p < peers.size(); ++p) {
            const std::string peer = peers[p].id;
            std::string err;
            const CommBytes chunk = m_tcp.read(peer, 256 * 1024, 20, &err);
            std::lock_guard<std::mutex> lock(m_mu);
            const int index = indexOfPeer(peer);
            if (index < 0) {
                continue;
            }
            Machine& machine = m_machines[static_cast<size_t>(index)];
            if (!err.empty()) {
                m_tcp.closePeer(peer);
                machine.tile.online = false;
                machine.tile.operating = false;
                machine.tile.peerId.clear();
                machine.frame.clear();
                continue;
            }
            if (chunk.empty()) {
                if (machine.tile.online && machine.lastRx != 0
                    && nowMs() - machine.lastRx > static_cast<uint64_t>(RemoteConst::kOfflineMs)) {
                    m_tcp.closePeer(peer);
                    machine.tile.online = false;
                    machine.tile.operating = false;
                    machine.tile.peerId.clear();
                    machine.frame.clear();
                }
                continue;
            }
            // 识别码通道上一张画面要几秒才收齐。有字节进来就说明还连着，不能等整帧
            machine.lastRx = nowMs();
            std::vector<Frame::Packet> packets;
            if (!machine.frame.push(chunk, &packets, &err)) {
                m_tcp.closePeer(peer);
                machine.tile.online = false;
                machine.tile.operating = false;
                machine.tile.peerId.clear();
                continue;
            }
            // 逐包处理。Hello 可能删掉别的条目，所以每包重新定位
            for (size_t i = 0; i < packets.size(); ++i) {
                const int slot = indexOfPeer(peer);
                if (slot < 0) {
                    break;
                }
                Machine& machine = m_machines[static_cast<size_t>(slot)];
                const Frame::Packet& packet = packets[i];
                machine.lastRx = nowMs();
                machine.tile.online = true;
                if (takePhase4(&machine, packet)) {
                    continue;
                }
                if (packet.channel == static_cast<uint8_t>(Frame::Channel::ChCursor)) {
                    if (packet.type == static_cast<uint8_t>(Frame::TypeCursor::TypeCursorShape)) {
                        CursorShapeMsg shape;
                        if (Messages::unpackCursorShape(packet.payload, &shape)) {
                            machine.tile.cursorShape.swap(shape.png);
                            machine.tile.cursorHotX = shape.hotX;
                            machine.tile.cursorHotY = shape.hotY;
                            machine.tile.cursorShapeW = shape.width;
                            machine.tile.cursorShapeH = shape.height;
                            machine.tile.cursorShapeSeq += 1;
                        }
                    } else {
                        CursorPosMsg cursor;
                        if (Messages::unpackCursorPos(packet.payload, &cursor)) {
                            machine.tile.cursorX = cursor.x;
                            machine.tile.cursorY = cursor.y;
                            machine.tile.cursorOn = cursor.visible;
                        }
                    }
                    continue;
                }
                if ((packet.channel == static_cast<uint8_t>(Frame::Channel::ChVideo) || packet.channel == static_cast<uint8_t>(Frame::Channel::ChThumb))
                    && packet.type == static_cast<uint8_t>(Frame::TypeVideo::TypeVideoFrame)) {
                    const uint64_t t0 = RemoteLog::tickMs();
                    machine.tile.bytesRx += packet.payload.size();
                    PictureMsg picture;
                    if (!Messages::unpackPicture(packet.payload, &picture)) {
                        continue;
                    }
                    // 原图 BGRA 经分片重组后可到十余 MB；JPEG/H.264 仍按更紧的上限过滤
                    const uint8_t picCodec = picture.codec == 0 ? 1 : picture.codec;
                    const size_t hardCap = picCodec == 3 ? 12u * 1024u * 1024u
                        : (picCodec == 4 ? 8u * 1024u * 1024u
                        : (picCodec == 2 ? 2u * 1024u * 1024u : Frame::kMaxPayload));
                    if (picture.imageW > 8192 || picture.imageH > 8192 || picture.jpeg.size() > hardCap) {
                        continue;
                    }
                    machine.tile.operable = picture.operable != 0;
                    if (packet.channel == static_cast<uint8_t>(Frame::Channel::ChVideo)) {
                        machine.tile.imageW = picture.imageW;
                        machine.tile.imageH = picture.imageH;
                        if (machine.tile.codec != picCodec) {
                            // 编码切换：丢掉上一模式的解码器与静帧，等新码流关键帧
                            if (machine.videoDec) {
                                machine.videoDec->closeDecoder();
                            }
                            machine.videoDecCodec = 0;
                            machine.desk.reset();
                            machine.tile.pixels.reset();
                            machine.tile.pixelsW = 0;
                            machine.tile.pixelsH = 0;
                        }
                        machine.tile.codec = picCodec;
                    } else if (machine.tile.jpeg.empty()) {
                        machine.tile.imageW = picture.imageW;
                        machine.tile.imageH = picture.imageH;
                    }
                    CommBytes* slot = packet.channel == static_cast<uint8_t>(Frame::Channel::ChThumb) ? &machine.tile.thumb : &machine.tile.jpeg;
                    const size_t cap = picCodec == 3 ? 12u * 1024u * 1024u
                        : (picCodec == 4 ? 8u * 1024u * 1024u
                        : (picCodec == 2 ? 2u * 1024u * 1024u : 512u * 1024u));
                    if (picture.jpeg.size() <= cap) {
                        slot->swap(picture.jpeg);
                    } else {
                        slot->clear();
                    }
                    if (packet.channel == static_cast<uint8_t>(Frame::Channel::ChThumb)) {
                        machine.tile.thumbSeq += 1;
                    } else {
                        machine.tile.pictureSeq += 1;
                        // 有主画面到达也算会话活跃，避免只盯墙看时误判空闲断开
                        m_lastLocalActivity = nowMs();
                        // H.264 / 原图在收包线程解成 BGRA。UI 100ms 才抽一次，中间帧不能丢，否则参考帧断了墙面一直黑
                        if (picCodec == 2 && !slot->empty()) {
                            if (!machine.videoDec) {
                                machine.videoDec.reset(new H264Codec());
                            }
                            machine.videoDecCodec = 2;
                            std::vector<unsigned char> bgra;
                            int w = 0;
                            int h = 0;
                            if (machine.videoDec->decode(slot->data(), static_cast<int>(slot->size()), &bgra, &w, &h)
                                && w > 0 && h > 0 && !bgra.empty()) {
                                std::shared_ptr<CommBytes> hold(new CommBytes());
                                hold->swap(bgra);
                                machine.tile.pixels = hold;
                                machine.tile.pixelsW = static_cast<uint32_t>(w);
                                machine.tile.pixelsH = static_cast<uint32_t>(h);
                                machine.tile.pixelsSeq += 1;
                            } else if (machine.tile.pixelsSeq == 0 && machine.tile.pictureSeq <= 3) {
                                RemoteLog::writef(RemoteLog::Warn, "解码", "H264未出画 · %s · %zuB",
                                    machine.videoDec->lastError(), slot->size());
                            }
                            // 解不出时保留解码器等下一包（SPS/IDR）；不要 closeDecoder
                        } else if (picCodec == 4 && !slot->empty()) {
                            if (!machine.desk) {
                                machine.desk.reset(new DeskDelta());
                            }
                            CommBytes frame;
                            int w = 0;
                            int h = 0;
                            if (machine.desk->apply(*slot, &frame, &w, &h) && w > 0 && h > 0 && !frame.empty()) {
                                std::shared_ptr<CommBytes> hold(new CommBytes());
                                hold->swap(frame);
                                machine.tile.pixels = hold;
                                machine.tile.pixelsW = static_cast<uint32_t>(w);
                                machine.tile.pixelsH = static_cast<uint32_t>(h);
                                machine.tile.pixelsSeq += 1;
                            }
                        } else if (picCodec == 3 && !slot->empty()
                            && picture.imageW > 0 && picture.imageH > 0
                            && slot->size() >= static_cast<size_t>(picture.imageW) * static_cast<size_t>(picture.imageH) * 4u) {
                            if (machine.videoDec) {
                                machine.videoDec->closeDecoder();
                            }
                            machine.videoDecCodec = 3;
                            std::shared_ptr<CommBytes> hold(new CommBytes(*slot));
                            machine.tile.pixels = hold;
                            machine.tile.pixelsW = picture.imageW;
                            machine.tile.pixelsH = picture.imageH;
                            machine.tile.pixelsSeq += 1;
                        } else if (picCodec == 1) {
                            if (machine.videoDec) {
                                machine.videoDec->closeDecoder();
                            }
                            machine.videoDecCodec = 1;
                            machine.tile.pixels.reset();
                            machine.tile.pixelsW = 0;
                            machine.tile.pixelsH = 0;
                        }
                        const uint64_t unpackMs = RemoteLog::tickMs() - t0;
                        RemoteLog::writef(RemoteLog::Info, "接收",
                            "主画面 peer=%s seq=%llu 解包%llums %zuB codec=%u %ux%u pixels=%llu",
                            machine.tile.peerId.c_str(),
                            static_cast<unsigned long long>(machine.tile.pictureSeq),
                            static_cast<unsigned long long>(unpackMs),
                            slot->size(),
                            static_cast<unsigned>(machine.tile.codec),
                            machine.tile.imageW,
                            machine.tile.imageH,
                            static_cast<unsigned long long>(machine.tile.pixelsSeq));
                    }
                } else if (packet.channel != static_cast<uint8_t>(Frame::Channel::ChControl)) {
                    continue;
                } else if (packet.type == static_cast<uint8_t>(Frame::Type::TypeHello)) {
                    HelloMsg hello;
                    if (!Messages::unpackHello(packet.payload, &hello)) {
                        continue;
                    }
                    adoptHello(peer, hello);
                } else if (packet.type == static_cast<uint8_t>(Frame::Type::TypeHeartbeat)) {
                    HeartbeatMsg beat;
                    if (!Messages::unpackHeartbeat(packet.payload, &beat)) {
                        continue;
                    }
                    HeartbeatAckMsg ack;
                    ack.peerMs = beat.ms;
                    ack.selfMs = nowMs();
                    enqueue(&machine, Messages::packHeartbeatAck(ack, &err));
                } else if (packet.type == static_cast<uint8_t>(Frame::Type::TypeHeartbeatAck)) {
                    HeartbeatAckMsg ack;
                    if (Messages::unpackHeartbeatAck(packet.payload, &ack) && ack.peerMs != 0 && nowMs() >= ack.peerMs) {
                        machine.tile.rttMs = static_cast<int>(nowMs() - ack.peerMs);
                    }
                } else if (packet.type == static_cast<uint8_t>(Frame::Type::TypeAuthResult)) {
                    AuthResultMsg ack;
                    const bool ok = Messages::unpackAuthResult(packet.payload, &ack);
                    if (ok && ack.code == 0) {
                        machine.tile.operating = (ack.perms & static_cast<uint32_t>(RemotePerm::PermOperate)) != 0;
                        machine.tile.hint.clear();
                        machine.authSecret.clear();
                        machine.authRound = 0;
                    } else if (ok && ack.code == 1 && machine.auth.method == static_cast<uint8_t>(AuthMethod::AuthMethodPassword)
                        && !ack.challenge.empty() && !machine.authSecret.empty() && machine.authRound < 1) {
                        const std::string proof = RemoteAuth().passwordProof(machine.authSecret, ack.challenge);
                        machine.authRound += 1;
                        if (proof.empty()) {
                            machine.tile.operating = false;
                            machine.tile.hint = "认证失败";
                            machine.authSecret.clear();
                        } else {
                            machine.auth.token = proof;
                            machine.auth.challenge = ack.challenge;
                            machine.wantAuth = true;
                            machine.tile.hint = "正在核对密码…";
                        }
                    } else {
                        machine.tile.operating = false;
                        machine.authSecret.clear();
                        if (ok && ack.code == 3) {
                            machine.tile.hint = "对方已拒绝本次操作";
                        } else if (ok && ack.code == 4) {
                            machine.tile.hint = "确认超时，已按拒绝处理";
                        } else if (ok && ack.code == 5) {
                            machine.tile.hint = "认证失败";
                        } else if (ok && ack.code == 6) {
                            machine.tile.hint = "连续认证失败，已锁定";
                        } else {
                            machine.tile.hint = "当前无法操作";
                        }
                    }
                } else if (packet.type == static_cast<uint8_t>(Frame::Type::TypeOperate)) {
                    OperateMsg op;
                    if (Messages::unpackOperate(packet.payload, &op) && op.action == static_cast<uint8_t>(Frame::OperateAction::OperateRelease)) {
                        if (machine.tile.operating) {
                            machine.tile.hint = "对方已释放操作";
                        }
                        machine.tile.operating = false;
                    }
                } else if (packet.type == static_cast<uint8_t>(Frame::Type::TypeBye)) {
                    machine.tile.online = false;
                    machine.tile.operating = false;
                }
            }
        }
        Sleep(10);
    }
    } catch (const std::exception& e) {
        RemoteCrash::alert("ControlSession.readMain", e.what(), true);
    } catch (...) {
        RemoteCrash::alert("ControlSession.readMain", "收包线程发生未捕获异常", true);
    }
}

void ControlSession::writeMain()
{
    try {
    std::vector<uint64_t> nextBeat;
    while (true) {
        std::vector<std::string> peers;
        std::vector<std::vector<CommBytes> > batches;
        std::vector<bool> auths;
        std::vector<AuthRequestMsg> authMsgs;
        std::vector<bool> releases;
        std::vector<bool> configs;
        std::vector<ConfigMsg> configMsgs;
        std::vector<bool> subs;
        std::vector<SubscribeMsg> subMsgs;
        std::vector<int> rtts;
        bool adaptive = true;
        bool run = false;
        // 锁里取走待发标志和队列，锁外再写套接字
        {
            std::lock_guard<std::mutex> lock(m_mu);
            run = m_run;
            if (nextBeat.size() != m_machines.size()) {
                nextBeat.assign(m_machines.size(), 0);
            }
            for (size_t i = 0; i < m_machines.size(); ++i) {
                peers.push_back(m_machines[i].tile.peerId);
                auths.push_back(m_machines[i].wantAuth);
                authMsgs.push_back(m_machines[i].auth);
                releases.push_back(m_machines[i].wantRelease);
                configs.push_back(m_machines[i].wantConfig);
                configMsgs.push_back(m_machines[i].config);
                subs.push_back(m_machines[i].wantSub);
                subMsgs.push_back(m_machines[i].subscribe);
                rtts.push_back(m_machines[i].tile.rttMs);
                adaptive = m_adaptive;
                m_machines[i].wantAuth = false;
                m_machines[i].wantRelease = false;
                m_machines[i].wantConfig = false;
                m_machines[i].wantSub = false;
                batches.push_back(m_machines[i].out);
                m_machines[i].out.clear();
            }
        }
        if (!run) {
            return;
        }
        std::string err;
        const uint64_t now = nowMs();
        // 按条目发心跳、操作申请、释放、配置和订阅，再发队列里的包
        for (size_t i = 0; i < peers.size(); ++i) {
            if (peers[i].empty()) {
                continue;
            }
            if (now >= nextBeat[i]) {
                HeartbeatMsg beat;
                beat.ms = now;
                m_tcp.write(peers[i], Messages::packHeartbeat(beat, &err), 1000, &err);
                if (i < rtts.size() && rtts[i] >= 0) {
                    NetStatsMsg stats;
                    stats.rttMs = static_cast<uint16_t>(rtts[i] > 65535 ? 65535 : rtts[i]);
                    stats.congested = (adaptive && rtts[i] >= 800) ? 1 : 0;
                    m_tcp.write(peers[i], Messages::packNetStats(stats, &err), 1000, &err);
                }
                nextBeat[i] = now + RemoteConst::kHeartbeatMs;
            }
            if (auths[i]) {
                AuthRequestMsg req = authMsgs[i];
                if (req.method == 0) {
                    req.method = static_cast<uint8_t>(AuthMethod::AuthMethodTrusted);
                    req.perms = static_cast<uint32_t>(RemotePerm::PermDefaultRequest);
                }
                m_tcp.write(peers[i], Messages::packAuthRequest(req, &err), 1000, &err);
            }
            if (releases[i]) {
                OperateMsg op;
                op.action = static_cast<uint8_t>(Frame::OperateAction::OperateRelease);
                m_tcp.write(peers[i], Messages::packOperate(op, &err), 1000, &err);
            }
            if (configs[i]) {
                m_tcp.write(peers[i], Messages::packConfig(configMsgs[i], &err), 1000, &err);
            }
            if (subs[i]) {
                m_tcp.write(peers[i], Messages::packSubscribe(subMsgs[i], &err), 1000, &err);
            }
            pumpUpload(peers[i]);
            for (size_t n = 0; n < batches[i].size(); ++n) {
                m_tcp.write(peers[i], batches[i][n], 1000, &err);
            }
        }
        Sleep(20);
    }
    } catch (const std::exception& e) {
        RemoteCrash::alert("ControlSession.writeMain", e.what(), true);
    } catch (...) {
        RemoteCrash::alert("ControlSession.writeMain", "发包线程发生未捕获异常", true);
    }
}

bool ControlSession::dialDevice(const std::string& address, const std::string& deviceId,
    const std::string& relayHost, int relayPort, const std::string& token, bool relayOn,
    const std::vector<std::string>& order, std::string* err)
{
    LinkDial dial;
    std::vector<std::string> steps = order;
    if (steps.empty()) {
        steps.push_back("direct");
        steps.push_back("relay");
    }
    return dial.reachOrdered(&m_tcp, address, RemotePorts::direct(), relayHost, relayPort, token, deviceId, steps, relayOn, err);
}

bool ControlSession::dialAccess(const std::string& host, int port, const std::string& deviceId, const std::string& code,
    const std::string& accessKey, std::string* err)
{
    std::string id = deviceId;
    for (size_t i = 0; i < id.size();) {
        if (id[i] == ' ') {
            id.erase(i, 1);
        } else {
            ++i;
        }
    }
    if (id.empty() || code.empty()) {
        if (err) {
            *err = "要填设备 ID 和验证码";
        }
        return false;
    }
    const std::string useHost = host.empty() ? AccessTunnel::defaultHost() : host;
    uintptr_t sock = 0;
    if (!AccessTunnel::open(useHost, port > 0 ? port : 443, m_identity, &sock, err)) {
        return false;
    }
    const std::string pair = AccessTunnel::tokenWord(accessKey);
    if (pair.empty()) {
        AccessTunnel::discard(sock);
        if (err) {
            *err = "还没有填写识别码配对口令";
        }
        return false;
    }
    const std::string line = "OPEN " + id + " " + pair + "\n";
    if (!AccessTunnel::writeLine(sock, line)) {
        AccessTunnel::discard(sock);
        if (err) {
            *err = "识别码通道写失败";
        }
        return false;
    }
    std::string reply;
    if (!AccessTunnel::readLine(sock, &reply, 8000) || reply.find("GO") == std::string::npos) {
        AccessTunnel::discard(sock);
        if (err) {
            *err = reply.find("DENY") != std::string::npos ? "对方没挂在域名上" : "识别码配对超时";
        }
        return false;
    }
    {
        std::lock_guard<std::mutex> lock(m_mu);
        m_accessCodes[id] = code;
    }
    if (!m_tcp.adopt(sock, "access:" + id, err)) {
        std::lock_guard<std::mutex> lock(m_mu);
        m_accessCodes.erase(id);
        return false;
    }
    return true;
}

}
