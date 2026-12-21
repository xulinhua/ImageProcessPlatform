/**
 * @file HuarayCamera.cpp
 * @brief 华睿 IMV SDK 完整封装：触发 / 回调 / 参数 / 断线
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "HuarayCamera.h"
#include <IMVApi.h>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {

bool isHuarayVendorName(const char* vendorName)
{
    char buf[128];
    size_t n = 0;
    if (!vendorName) {
        vendorName = "";
    }
    for (; vendorName[n] && n + 1 < sizeof(buf); ++n) {
        const char c = vendorName[n];
        buf[n] = (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
    }
    buf[n] = 0;
    if (std::strstr(buf, "hikvision") || std::strstr(buf, "hikrobot") || std::strstr(buf, "hik ")
        || std::strstr(buf, "basler") || std::strstr(buf, "flir") || std::strstr(buf, "pointgrey")
        || std::strstr(buf, "ids imaging")) {
        return false;
    }
    if (!buf[0]) {
        return true;
    }
    return std::strstr(buf, "huaray") != 0
        || std::strstr(buf, "irayple") != 0
        || std::strstr(buf, "dahua") != 0
        || std::strstr(buf, "machine vision") != 0;
}

std::string imvErr(int code, const char* what)
{
    char buf[160];
    sprintf_s(buf, "%s failed, IMV code=%d", what ? what : "IMV", code);
    return std::string(buf);
}

Vision::CameraErrorCode mapImv(int code)
{
    if (code == IMV_OK) {
        return Vision::CameraErrorCode::Ok;
    }
    if (code == IMV_TIMEOUT) {
        return Vision::CameraErrorCode::Timeout;
    }
    if (code == IMV_INVALID_PARAM) {
        return Vision::CameraErrorCode::InvalidParameter;
    }
    if (code == IMV_INVALID_HANDLE) {
        return Vision::CameraErrorCode::NotOpen;
    }
    return Vision::CameraErrorCode::Internal;
}

HsCommData::HsImage frameToHs(IMV_HANDLE handle, const IMV_Frame& frame, int64_t frameId, std::string* err)
{
    const int w = static_cast<int>(frame.frameInfo.width);
    const int h = static_cast<int>(frame.frameInfo.height);
    if (w <= 0 || h <= 0 || !frame.pData) {
        if (err) {
            *err = "华睿帧无效";
        }
        return HsCommData::HsImage();
    }

    const IMV_EPixelType px = frame.frameInfo.pixelFormat;
    const unsigned char* data = reinterpret_cast<const unsigned char*>(frame.pData);
    std::vector<unsigned char> converted;
    const char* enc = 0;
    int stride = w;

    if (px == gvspPixelMono8) {
        enc = "mono8";
        stride = w;
    } else if (px == gvspPixelRGB8) {
        enc = "rgb8";
        stride = w * 3;
    } else if (px == gvspPixelBGR8) {
        enc = "bgr8";
        stride = w * 3;
    } else {
        // Bayer / 其它格式：用 SDK PixelConvert 转 BGR8，禁止把 Bayer 当成 mono8
        if (!handle) {
            if (err) {
                *err = "华睿非 Mono/BGR 帧需要有效句柄才能 PixelConvert";
            }
            return HsCommData::HsImage();
        }
        const size_t bgrSize = static_cast<size_t>(w) * static_cast<size_t>(h) * 3u;
        converted.resize(bgrSize);
        IMV_PixelConvertParam cv;
        std::memset(&cv, 0, sizeof(cv));
        cv.nWidth = frame.frameInfo.width;
        cv.nHeight = frame.frameInfo.height;
        cv.ePixelFormat = px;
        cv.pSrcData = frame.pData;
        cv.nSrcDataLen = frame.frameInfo.size;
        cv.nPaddingX = frame.frameInfo.paddingX;
        cv.nPaddingY = frame.frameInfo.paddingY;
        cv.eBayerDemosaic = demosaicNearestNeighbor;
        cv.eDstPixelFormat = gvspPixelBGR8;
        cv.pDstBuf = converted.data();
        cv.nDstBufSize = static_cast<unsigned int>(bgrSize);
        cv.nDemosaicThreads = 1;
        const int cret = IMV_PixelConvert(handle, &cv);
        if (cret != IMV_OK) {
            if (err) {
                char buf[160];
                sprintf_s(buf, "华睿像素格式转换失败(需 Bayer->BGR8), IMV=%d pixel=0x%X",
                          cret, static_cast<unsigned int>(px));
                *err = buf;
            }
            return HsCommData::HsImage();
        }
        enc = "bgr8";
        stride = w * 3;
        data = converted.data();
    }
    return HsCommData::HsImage::fromRaw(data, w, h, stride, enc, frameId);
}

void huarayFrameThunk(IMV_Frame* pFrame, void* pUser)
{
    Vision::HuarayCamera* self = reinterpret_cast<Vision::HuarayCamera*>(pUser);
    if (self) {
        self->onSdkFrame(pFrame);
    }
}

void huarayConnectThunk(const IMV_SConnectArg* pArg, void* pUser)
{
    Vision::HuarayCamera* self = reinterpret_cast<Vision::HuarayCamera*>(pUser);
    if (self && pArg) {
        self->onSdkConnect(static_cast<int>(pArg->event));
    }
}

} // namespace

namespace Vision {

// 构造华睿相机实例，初始化临界区
HuarayCamera::HuarayCamera()
    : m_handle(0)
    , m_open(false)
    , m_grabbing(false)
    , m_triggerMode(CameraTriggerMode::Continuous)
    , m_triggerSource("Line1")
    , m_errorCode(CameraErrorCode::Ok)
    , m_frameCb(0)
    , m_frameUser(0)
    , m_eventCb(0)
    , m_eventUser(0)
    , m_callbackFrameId(0)
    , m_lockInit(false)
{
    InitializeCriticalSection(&m_lock);
    m_lockInit = true;
}

// 关闭设备并释放临界区
HuarayCamera::~HuarayCamera()
{
    close();
    if (m_lockInit) {
        DeleteCriticalSection(&m_lock);
        m_lockInit = false;
    }
}

// 记录统一错误码与错误文本
void HuarayCamera::setError(CameraErrorCode code, const std::string& msg)
{
    m_errorCode = code;
    m_error = msg;
}

// 未打开时写入错误并返回 false
bool HuarayCamera::ensureOpen()
{
    if (m_open && m_handle) {
        return true;
    }
    setError(CameraErrorCode::NotOpen, "华睿相机未打开");
    return false;
}

// 返回厂商键 huaray
std::string HuarayCamera::vendorId() const
{
    return "huaray";
}

// 返回当前打开的序列号
std::string HuarayCamera::serialNumber() const
{
    return m_serial;
}

// 返回最近一次错误码
CameraErrorCode HuarayCamera::lastErrorCode() const
{
    return m_errorCode;
}

// 返回最近一次错误文本
std::string HuarayCamera::lastError() const
{
    return m_error;
}

// 枚举本机华睿相机
std::vector<CameraDeviceInfo> HuarayCamera::enumerateDevices()
{
    std::vector<CameraDeviceInfo> out;
    IMV_DeviceList list;
    std::memset(&list, 0, sizeof(list));
    const int ret = IMV_EnumDevices(&list, interfaceTypeAll);
    if (ret != IMV_OK || list.nDevNum == 0 || !list.pDevInfo) {
        return out;
    }
    for (unsigned int i = 0; i < list.nDevNum; ++i) {
        const IMV_DeviceInfo& d = list.pDevInfo[i];
        if (!isHuarayVendorName(d.vendorName)) {
            continue;
        }
        CameraDeviceInfo info;
        info.vendorId = "huaray";
        info.serial = d.serialNumber;
        info.model = d.modelName;
        info.key = std::string("huaray:") + d.serialNumber;
        info.title = std::string(d.modelName) + " [" + d.serialNumber + "]";
        info.params.insert("vendor", std::string("huaray"));
        info.params.insert("serialNumber", std::string(d.serialNumber));
        info.params.insert("model", std::string(d.modelName));
        info.params.insert("vendorName", std::string(d.vendorName));
        info.params.insert("cameraKey", info.key);
        out.push_back(info);
    }
    return out;
}

// 按序列号打开设备，不自动开始取流
bool HuarayCamera::open(const ParamMap& params)
{
    close();
    m_error.clear();
    m_errorCode = CameraErrorCode::Ok;
    m_serial = params.value("serialNumber").toString();
    if (m_serial.empty()) {
        m_serial = params.value("serial").toString();
    }
    IMV_DeviceList list;
    std::memset(&list, 0, sizeof(list));
    int ret = IMV_EnumDevices(&list, interfaceTypeAll);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, "IMV_EnumDevices"));
        return false;
    }
    if (list.nDevNum == 0) {
        setError(CameraErrorCode::Internal, "未发现华睿相机");
        return false;
    }
    unsigned int index = 0;
    bool found = false;
    if (!m_serial.empty()) {
        for (unsigned int i = 0; i < list.nDevNum; ++i) {
            if (!isHuarayVendorName(list.pDevInfo[i].vendorName)) {
                continue;
            }
            if (m_serial == list.pDevInfo[i].serialNumber) {
                index = i;
                found = true;
                break;
            }
        }
        if (!found) {
            setError(CameraErrorCode::InvalidParameter, "找不到序列号对应的华睿相机: " + m_serial);
            return false;
        }
    } else {
        for (unsigned int i = 0; i < list.nDevNum; ++i) {
            if (!isHuarayVendorName(list.pDevInfo[i].vendorName)) {
                continue;
            }
            index = i;
            m_serial = list.pDevInfo[i].serialNumber;
            found = true;
            break;
        }
        if (!found) {
            setError(CameraErrorCode::Internal, "No Huaray camera found");
            return false;
        }
    }

    IMV_HANDLE handle = 0;
    ret = IMV_CreateHandle(&handle, modeByIndex, &index);
    if (ret != IMV_OK || !handle) {
        setError(mapImv(ret), imvErr(ret, "IMV_CreateHandle"));
        return false;
    }
    ret = IMV_Open(handle);
    if (ret != IMV_OK) {
        IMV_DestroyHandle(handle);
        if (ret == IMV_ERROR) {
            setError(CameraErrorCode::AccessDenied, imvErr(ret, "IMV_Open"));
        } else {
            setError(mapImv(ret), imvErr(ret, "IMV_Open"));
        }
        return false;
    }

    // 打开后订阅断线；不强制 TriggerMode，不自动 StartGrabbing
    IMV_SubscribeConnectArg(handle, huarayConnectThunk, this);

    m_handle = handle;
    m_open = true;
    m_grabbing = false;
    m_triggerMode = CameraTriggerMode::Continuous;
    return true;
}

// 停止取流、注销回调并关闭设备
void HuarayCamera::close()
{
    EnterCriticalSection(&m_lock);
    CameraFrameCallback frameCb = m_frameCb;
    void* frameUser = m_frameUser;
    (void)frameCb;
    (void)frameUser;
    m_frameCb = 0;
    m_frameUser = 0;
    m_eventCb = 0;
    m_eventUser = 0;
    LeaveCriticalSection(&m_lock);

    if (m_handle) {
        IMV_HANDLE handle = reinterpret_cast<IMV_HANDLE>(m_handle);
        if (m_grabbing) {
            IMV_StopGrabbing(handle);
            m_grabbing = false;
        }
        // 清除异步取帧回调
        IMV_AttachGrabbing(handle, 0, 0);
        IMV_Close(handle);
        IMV_DestroyHandle(handle);
        m_handle = 0;
    }
    m_open = false;
}

// 返回是否已打开
bool HuarayCamera::isOpen() const
{
    return m_open && m_handle;
}

// 返回是否正在取流
bool HuarayCamera::isGrabbing() const
{
    return m_grabbing;
}

// 在已持锁时写入触发模式到 SDK
bool HuarayCamera::applyTriggerModeUnlocked(CameraTriggerMode mode)
{
    IMV_HANDLE handle = reinterpret_cast<IMV_HANDLE>(m_handle);
    int ret = IMV_OK;
    if (mode == CameraTriggerMode::Continuous) {
        ret = IMV_SetEnumFeatureSymbol(handle, "TriggerMode", "Off");
        if (ret != IMV_OK) {
            setError(mapImv(ret), imvErr(ret, "Set TriggerMode Off"));
            return false;
        }
    } else if (mode == CameraTriggerMode::Software) {
        ret = IMV_SetEnumFeatureSymbol(handle, "TriggerMode", "On");
        if (ret != IMV_OK) {
            setError(mapImv(ret), imvErr(ret, "Set TriggerMode On"));
            return false;
        }
        ret = IMV_SetEnumFeatureSymbol(handle, "TriggerSource", "Software");
        if (ret != IMV_OK) {
            setError(mapImv(ret), imvErr(ret, "Set TriggerSource Software"));
            return false;
        }
        m_triggerSource = "Software";
    } else { // Hardware
        ret = IMV_SetEnumFeatureSymbol(handle, "TriggerMode", "On");
        if (ret != IMV_OK) {
            setError(mapImv(ret), imvErr(ret, "Set TriggerMode On"));
            return false;
        }
        std::string src = m_triggerSource;
        if (src.empty() || src == "Software") {
            src = "Line1";
        }
        ret = IMV_SetEnumFeatureSymbol(handle, "TriggerSource", src.c_str());
        if (ret != IMV_OK) {
            // 回退 Line0
            ret = IMV_SetEnumFeatureSymbol(handle, "TriggerSource", "Line0");
            if (ret != IMV_OK) {
                setError(mapImv(ret), imvErr(ret, "Set TriggerSource Line"));
                return false;
            }
            src = "Line0";
        }
        m_triggerSource = src;
    }
    m_triggerMode = mode;
    m_errorCode = CameraErrorCode::Ok;
    m_error.clear();
    return true;
}

// 将 Continuous/Software/Hardware 落到 TriggerMode 与 TriggerSource
bool HuarayCamera::setTriggerMode(CameraTriggerMode mode)
{
    if (!ensureOpen()) {
        return false;
    }
    EnterCriticalSection(&m_lock);
    const bool ok = applyTriggerModeUnlocked(mode);
    LeaveCriticalSection(&m_lock);
    return ok;
}

// 由 TriggerMode/TriggerSource 还原逻辑触发模式
bool HuarayCamera::getTriggerMode(CameraTriggerMode* mode)
{
    if (!mode) {
        setError(CameraErrorCode::InvalidParameter, "mode 为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    // 以逻辑缓存为主，并核对 TriggerMode 特征
    IMV_String sym;
    std::memset(&sym, 0, sizeof(sym));
    IMV_HANDLE handle = reinterpret_cast<IMV_HANDLE>(m_handle);
    const int ret = IMV_GetEnumFeatureSymbol(handle, "TriggerMode", &sym);
    if (ret == IMV_OK) {
        if (std::strcmp(sym.str, "Off") == 0) {
            m_triggerMode = CameraTriggerMode::Continuous;
        } else {
            IMV_String src;
            std::memset(&src, 0, sizeof(src));
            if (IMV_GetEnumFeatureSymbol(handle, "TriggerSource", &src) == IMV_OK) {
                m_triggerSource = src.str;
                if (std::strcmp(src.str, "Software") == 0) {
                    m_triggerMode = CameraTriggerMode::Software;
                } else {
                    m_triggerMode = CameraTriggerMode::Hardware;
                }
            }
        }
    }
    *mode = m_triggerMode;
    return true;
}

// 写入 TriggerSource（Software / Line0 / Line1 等）
bool HuarayCamera::setTriggerSource(const std::string& sourceSymbol)
{
    if (!ensureOpen()) {
        return false;
    }
    if (sourceSymbol.empty()) {
        setError(CameraErrorCode::InvalidParameter, "TriggerSource 为空");
        return false;
    }
    IMV_HANDLE handle = reinterpret_cast<IMV_HANDLE>(m_handle);
    const int ret = IMV_SetEnumFeatureSymbol(handle, "TriggerSource", sourceSymbol.c_str());
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, "Set TriggerSource"));
        return false;
    }
    m_triggerSource = sourceSymbol;
    if (sourceSymbol == "Software") {
        m_triggerMode = CameraTriggerMode::Software;
    } else if (m_triggerMode == CameraTriggerMode::Continuous) {
        // 仅改源不强制改模式
    } else {
        m_triggerMode = CameraTriggerMode::Hardware;
    }
    return true;
}

// 读出当前 TriggerSource 符号
bool HuarayCamera::getTriggerSource(std::string* sourceSymbol)
{
    if (!sourceSymbol) {
        setError(CameraErrorCode::InvalidParameter, "source 为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    IMV_String src;
    std::memset(&src, 0, sizeof(src));
    const int ret = IMV_GetEnumFeatureSymbol(reinterpret_cast<IMV_HANDLE>(m_handle), "TriggerSource", &src);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, "Get TriggerSource"));
        return false;
    }
    *sourceSymbol = src.str;
    m_triggerSource = *sourceSymbol;
    return true;
}

// 发送软触发
bool HuarayCamera::executeSoftwareTrigger()
{
    if (!ensureOpen()) {
        return false;
    }
    const int ret = IMV_ExecuteCommandFeature(reinterpret_cast<IMV_HANDLE>(m_handle), "TriggerSoftware");
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, "TriggerSoftware"));
        return false;
    }
    return true;
}

// 开始取流
bool HuarayCamera::startGrabbing()
{
    if (!ensureOpen()) {
        return false;
    }
    if (m_grabbing) {
        return true;
    }
    IMV_HANDLE handle = reinterpret_cast<IMV_HANDLE>(m_handle);
    EnterCriticalSection(&m_lock);
    if (m_frameCb) {
        const int aret = IMV_AttachGrabbing(handle, huarayFrameThunk, this);
        if (aret != IMV_OK) {
            LeaveCriticalSection(&m_lock);
            setError(mapImv(aret), imvErr(aret, "IMV_AttachGrabbing"));
            return false;
        }
    } else {
        IMV_AttachGrabbing(handle, 0, 0);
    }
    LeaveCriticalSection(&m_lock);
    const int ret = IMV_StartGrabbing(handle);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, "IMV_StartGrabbing"));
        return false;
    }
    m_grabbing = true;
    return true;
}

// 停止取流，保持打开
bool HuarayCamera::stopGrabbing()
{
    if (!m_handle) {
        m_grabbing = false;
        return true;
    }
    if (!m_grabbing) {
        return true;
    }
    IMV_HANDLE handle = reinterpret_cast<IMV_HANDLE>(m_handle);
    const int ret = IMV_StopGrabbing(handle);
    m_grabbing = false;
    IMV_AttachGrabbing(handle, 0, 0);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, "IMV_StopGrabbing"));
        return false;
    }
    return true;
}

// 同步取一帧
HsCommData::HsImage HuarayCamera::grab(int64_t frameId, int timeoutMs, std::string* err)
{
    if (!ensureOpen()) {
        if (err) {
            *err = m_error;
        }
        return HsCommData::HsImage();
    }
    EnterCriticalSection(&m_lock);
    const bool hasCb = (m_frameCb != 0);
    const CameraTriggerMode mode = m_triggerMode;
    LeaveCriticalSection(&m_lock);
    if (hasCb) {
        setError(CameraErrorCode::Busy, "已注册帧回调，不能同步 grab（与 SDK 互斥）");
        if (err) {
            *err = m_error;
        }
        return HsCommData::HsImage();
    }
    if (!m_grabbing) {
        setError(CameraErrorCode::Busy, "未 startGrabbing");
        if (err) {
            *err = m_error;
        }
        return HsCommData::HsImage();
    }
    IMV_HANDLE handle = reinterpret_cast<IMV_HANDLE>(m_handle);
    IMV_Frame frame;
    std::memset(&frame, 0, sizeof(frame));
    const int to = timeoutMs > 0 ? timeoutMs : 2000;
    int ret = IMV_GetFrame(handle, &frame, static_cast<unsigned int>(to));
    if (ret == IMV_TIMEOUT) {
        // 仅软触发模式补发软触发；硬触发保持模式不变
        if (mode == CameraTriggerMode::Software) {
            IMV_ExecuteCommandFeature(handle, "TriggerSoftware");
            ret = IMV_GetFrame(handle, &frame, static_cast<unsigned int>(to));
        }
    }
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, "IMV_GetFrame"));
        if (err) {
            *err = m_error;
        }
        return HsCommData::HsImage();
    }
    HsCommData::HsImage img = frameToHs(m_handle, frame, frameId, err);
    IMV_ReleaseFrame(handle, &frame);
    if (img.isNull()) {
        if (err && err->empty()) {
            *err = "华睿帧转换失败";
        }
        setError(CameraErrorCode::Internal, err ? *err : "华睿帧转换失败");
    } else {
        m_errorCode = CameraErrorCode::Ok;
        m_error.clear();
    }
    return img;
}

// 注册帧回调，须在 startGrabbing 前调用
bool HuarayCamera::setFrameCallback(CameraFrameCallback cb, void* user)
{
    if (!ensureOpen()) {
        return false;
    }
    if (m_grabbing) {
        setError(CameraErrorCode::Busy, "取流中不能更改帧回调，请先 stopGrabbing");
        return false;
    }
    EnterCriticalSection(&m_lock);
    m_frameCb = cb;
    m_frameUser = user;
    LeaveCriticalSection(&m_lock);
    return true;
}

// 清除帧回调
bool HuarayCamera::clearFrameCallback()
{
    return setFrameCallback(0, 0);
}

// 注册设备事件回调
bool HuarayCamera::setEventCallback(CameraEventCallback cb, void* user)
{
    EnterCriticalSection(&m_lock);
    m_eventCb = cb;
    m_eventUser = user;
    LeaveCriticalSection(&m_lock);
    return true;
}

// 清除事件回调
bool HuarayCamera::clearEventCallback()
{
    return setEventCallback(0, 0);
}

// 配置 IMV 取流缓冲个数；取流中拒绝修改
bool HuarayCamera::setBufferCount(unsigned int count)
{
    if (!ensureOpen()) {
        return false;
    }
    if (m_grabbing) {
        setError(CameraErrorCode::Busy, "取流中不能设置缓冲数");
        return false;
    }
    const int ret = IMV_SetBufferCount(reinterpret_cast<IMV_HANDLE>(m_handle), count);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, "IMV_SetBufferCount"));
        return false;
    }
    return true;
}

// SDK 帧到达回调入口
void HuarayCamera::onSdkFrame(void* pFrame)
{
    IMV_Frame* frame = reinterpret_cast<IMV_Frame*>(pFrame);
    if (!frame) {
        return;
    }
    CameraFrameCallback cb = 0;
    void* user = 0;
    int64_t fid = 0;
    EnterCriticalSection(&m_lock);
    cb = m_frameCb;
    user = m_frameUser;
    fid = ++m_callbackFrameId;
    LeaveCriticalSection(&m_lock);
    if (!cb) {
        return;
    }
    std::string err;
    HsCommData::HsImage img = frameToHs(m_handle, *frame, fid, &err);
    if (!img.isNull()) {
        cb(&img, user);
    }
}

// SDK 连接事件入口
void HuarayCamera::onSdkConnect(int evType)
{
    CameraEventCallback cb = 0;
    void* user = 0;
    EnterCriticalSection(&m_lock);
    cb = m_eventCb;
    user = m_eventUser;
    LeaveCriticalSection(&m_lock);

    if (evType == static_cast<int>(offLine)) {
        // 标记关闭，避免陈旧句柄仍报 isOpen
        m_grabbing = false;
        m_open = false;
        setError(CameraErrorCode::Disconnected, "华睿设备离线");
        if (cb) {
            cb(static_cast<int>(CameraEventCode::Disconnected), "device offline", user);
        }
        // 释放 SDK 句柄
        if (m_handle) {
            IMV_HANDLE handle = reinterpret_cast<IMV_HANDLE>(m_handle);
            IMV_AttachGrabbing(handle, 0, 0);
            IMV_Close(handle);
            IMV_DestroyHandle(handle);
            m_handle = 0;
        }
    } else if (evType == static_cast<int>(onLine)) {
        if (cb) {
            cb(static_cast<int>(CameraEventCode::Reconnected), "device online", user);
        }
    }
}

// 按名读取 IMV 整型 GenICam 特征
bool HuarayCamera::getFeatureInt(const char* name, int64_t* value)
{
    if (!name || !value) {
        setError(CameraErrorCode::InvalidParameter, "参数为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    const int ret = IMV_GetIntFeatureValue(reinterpret_cast<IMV_HANDLE>(m_handle), name, value);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, name));
        return false;
    }
    return true;
}

// 按名写入 IMV 整型 GenICam 特征
bool HuarayCamera::setFeatureInt(const char* name, int64_t value)
{
    if (!name) {
        setError(CameraErrorCode::InvalidParameter, "name 为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    const int ret = IMV_SetIntFeatureValue(reinterpret_cast<IMV_HANDLE>(m_handle), name, value);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, name));
        return false;
    }
    return true;
}

// 查询整型特征允许的最小/最大值
bool HuarayCamera::getFeatureIntRange(const char* name, int64_t* minV, int64_t* maxV)
{
    if (!name || !minV || !maxV) {
        setError(CameraErrorCode::InvalidParameter, "参数为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    IMV_HANDLE h = reinterpret_cast<IMV_HANDLE>(m_handle);
    int ret = IMV_GetIntFeatureMin(h, name, minV);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, name));
        return false;
    }
    ret = IMV_GetIntFeatureMax(h, name, maxV);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, name));
        return false;
    }
    return true;
}

// 按名读取 IMV 浮点 GenICam 特征
bool HuarayCamera::getFeatureFloat(const char* name, double* value)
{
    if (!name || !value) {
        setError(CameraErrorCode::InvalidParameter, "参数为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    const int ret = IMV_GetDoubleFeatureValue(reinterpret_cast<IMV_HANDLE>(m_handle), name, value);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, name));
        return false;
    }
    return true;
}

// 按名写入 IMV 浮点 GenICam 特征
bool HuarayCamera::setFeatureFloat(const char* name, double value)
{
    if (!name) {
        setError(CameraErrorCode::InvalidParameter, "name 为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    const int ret = IMV_SetDoubleFeatureValue(reinterpret_cast<IMV_HANDLE>(m_handle), name, value);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, name));
        return false;
    }
    return true;
}

// 查询浮点特征允许的最小/最大值
bool HuarayCamera::getFeatureFloatRange(const char* name, double* minV, double* maxV)
{
    if (!name || !minV || !maxV) {
        setError(CameraErrorCode::InvalidParameter, "参数为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    IMV_HANDLE h = reinterpret_cast<IMV_HANDLE>(m_handle);
    int ret = IMV_GetDoubleFeatureMin(h, name, minV);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, name));
        return false;
    }
    ret = IMV_GetDoubleFeatureMax(h, name, maxV);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, name));
        return false;
    }
    return true;
}

// 按名读取 IMV 布尔特征
bool HuarayCamera::getFeatureBool(const char* name, bool* value)
{
    if (!name || !value) {
        setError(CameraErrorCode::InvalidParameter, "参数为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    const int ret = IMV_GetBoolFeatureValue(reinterpret_cast<IMV_HANDLE>(m_handle), name, value);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, name));
        return false;
    }
    return true;
}

// 按名写入 IMV 布尔特征
bool HuarayCamera::setFeatureBool(const char* name, bool value)
{
    if (!name) {
        setError(CameraErrorCode::InvalidParameter, "name 为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    const int ret = IMV_SetBoolFeatureValue(reinterpret_cast<IMV_HANDLE>(m_handle), name, value);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, name));
        return false;
    }
    return true;
}

// 读枚举特征当前符号字符串
bool HuarayCamera::getFeatureEnum(const char* name, std::string* symbol)
{
    if (!name || !symbol) {
        setError(CameraErrorCode::InvalidParameter, "参数为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    IMV_String s;
    std::memset(&s, 0, sizeof(s));
    const int ret = IMV_GetEnumFeatureSymbol(reinterpret_cast<IMV_HANDLE>(m_handle), name, &s);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, name));
        return false;
    }
    *symbol = s.str;
    return true;
}

// 按符号写入枚举特征
bool HuarayCamera::setFeatureEnum(const char* name, const char* symbol)
{
    if (!name || !symbol) {
        setError(CameraErrorCode::InvalidParameter, "参数为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    const int ret = IMV_SetEnumFeatureSymbol(reinterpret_cast<IMV_HANDLE>(m_handle), name, symbol);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, name));
        return false;
    }
    return true;
}

// 按名读取字符串特征
bool HuarayCamera::getFeatureString(const char* name, std::string* value)
{
    if (!name || !value) {
        setError(CameraErrorCode::InvalidParameter, "参数为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    IMV_String s;
    std::memset(&s, 0, sizeof(s));
    const int ret = IMV_GetStringFeatureValue(reinterpret_cast<IMV_HANDLE>(m_handle), name, &s);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, name));
        return false;
    }
    *value = s.str;
    return true;
}

// 按名写入字符串特征
bool HuarayCamera::setFeatureString(const char* name, const char* value)
{
    if (!name || !value) {
        setError(CameraErrorCode::InvalidParameter, "参数为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    const int ret = IMV_SetStringFeatureValue(reinterpret_cast<IMV_HANDLE>(m_handle), name, value);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, name));
        return false;
    }
    return true;
}

// 执行 IMV Command 节点（如 TriggerSoftware）
bool HuarayCamera::executeCommand(const char* name)
{
    if (!name) {
        setError(CameraErrorCode::InvalidParameter, "name 为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    const int ret = IMV_ExecuteCommandFeature(reinterpret_cast<IMV_HANDLE>(m_handle), name);
    if (ret != IMV_OK) {
        setError(mapImv(ret), imvErr(ret, name));
        return false;
    }
    return true;
}

// 读 ExposureTime，单位微秒
bool HuarayCamera::getExposure(double* us)
{
    return getFeatureFloat("ExposureTime", us);
}
// 写 ExposureTime，单位微秒
bool HuarayCamera::setExposure(double us)
{
    return setFeatureFloat("ExposureTime", us);
}
// 查询 ExposureTime 可设区间
bool HuarayCamera::getExposureRange(double* minUs, double* maxUs)
{
    return getFeatureFloatRange("ExposureTime", minUs, maxUs);
}
// 读增益：优先特征 Gain，失败回退 GainRaw
bool HuarayCamera::getGain(double* gain)
{
    if (getFeatureFloat("Gain", gain)) {
        return true;
    }
    return getFeatureFloat("GainRaw", gain);
}
// 写增益：优先 Gain，失败回退 GainRaw；越界由 SDK 返回失败
bool HuarayCamera::setGain(double gain)
{
    if (setFeatureFloat("Gain", gain)) {
        return true;
    }
    return setFeatureFloat("GainRaw", gain);
}
// 查询 Gain 或 GainRaw 的可设区间
bool HuarayCamera::getGainRange(double* minGain, double* maxGain)
{
    if (getFeatureFloatRange("Gain", minGain, maxGain)) {
        return true;
    }
    return getFeatureFloatRange("GainRaw", minGain, maxGain);
}
// 读 AcquisitionFrameRate，失败则用 ResultingFrameRate
bool HuarayCamera::getFrameRate(double* fps)
{
    if (!getFeatureFloat("AcquisitionFrameRate", fps)) {
        return getFeatureFloat("ResultingFrameRate", fps);
    }
    return true;
}
// 写 AcquisitionFrameRate
bool HuarayCamera::setFrameRate(double fps)
{
    return setFeatureFloat("AcquisitionFrameRate", fps);
}
// 读 ROI Width
bool HuarayCamera::getWidth(int64_t* w)
{
    return getFeatureInt("Width", w);
}
// 读 ROI Height
bool HuarayCamera::getHeight(int64_t* h)
{
    return getFeatureInt("Height", h);
}
// 写 ROI Width（通常需停流）
bool HuarayCamera::setWidth(int64_t w)
{
    return setFeatureInt("Width", w);
}
// 写 ROI Height（通常需停流）
bool HuarayCamera::setHeight(int64_t h)
{
    return setFeatureInt("Height", h);
}
// 读 OffsetX
bool HuarayCamera::getOffsetX(int64_t* x)
{
    return getFeatureInt("OffsetX", x);
}
// 读 OffsetY
bool HuarayCamera::getOffsetY(int64_t* y)
{
    return getFeatureInt("OffsetY", y);
}
// 写 OffsetX
bool HuarayCamera::setOffsetX(int64_t x)
{
    return setFeatureInt("OffsetX", x);
}
// 写 OffsetY
bool HuarayCamera::setOffsetY(int64_t y)
{
    return setFeatureInt("OffsetY", y);
}
// 读 PixelFormat 枚举符号
bool HuarayCamera::getPixelFormat(std::string* symbol)
{
    return getFeatureEnum("PixelFormat", symbol);
}
// 写 PixelFormat；切换时常需停流
bool HuarayCamera::setPixelFormat(const std::string& symbol)
{
    return setFeatureEnum("PixelFormat", symbol.c_str());
}

}
