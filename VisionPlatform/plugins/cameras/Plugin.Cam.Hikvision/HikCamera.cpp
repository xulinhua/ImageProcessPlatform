/**
 * @file HikCamera.cpp
 * @brief 海康 MVS SDK 完整封装：触发 / 回调 / 参数 / 断线
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "HikCamera.h"
#include "MvCameraControl.h"
#include <cstdio>
#include <cstring>
#include <vector>

namespace {

std::string hikErr(int code, const char* what)
{
    char buf[160];
    sprintf_s(buf, "%s failed, MV code=0x%X", what ? what : "MV", static_cast<unsigned int>(code));
    return std::string(buf);
}

Vision::CameraErrorCode mapMv(int code)
{
    if (code == MV_OK) {
        return Vision::CameraErrorCode::Ok;
    }
    if (code == MV_E_NODATA) {
        return Vision::CameraErrorCode::Timeout;
    }
    if (code == MV_E_PARAMETER) {
        return Vision::CameraErrorCode::InvalidParameter;
    }
    if (code == MV_E_HANDLE) {
        return Vision::CameraErrorCode::NotOpen;
    }
    if (code == MV_E_SUPPORT) {
        return Vision::CameraErrorCode::Unsupported;
    }
    if (code == static_cast<int>(0x80000005)) {
        return Vision::CameraErrorCode::AccessDenied;
    }
    return Vision::CameraErrorCode::Internal;
}

HsCommData::HsImage frameToHs(const MV_FRAME_OUT_INFO_EX& info, unsigned char* data, int64_t frameId, std::string* err)
{
    const int w = static_cast<int>(info.nWidth);
    const int h = static_cast<int>(info.nHeight);
    if (w <= 0 || h <= 0 || !data) {
        if (err) {
            *err = "海康帧无效";
        }
        return HsCommData::HsImage();
    }
    const unsigned int px = static_cast<unsigned int>(info.enPixelType);
    const char* enc = "mono8";
    int stride = w;
    if (px == PixelType_Gvsp_Mono8) {
        enc = "mono8";
        stride = w;
    } else if (px == PixelType_Gvsp_RGB8_Packed) {
        enc = "rgb8";
        stride = w * 3;
    } else if (px == PixelType_Gvsp_BGR8_Packed) {
        enc = "bgr8";
        stride = w * 3;
    } else if (info.nFrameLen >= static_cast<unsigned int>(w * h) && info.nFrameLen < static_cast<unsigned int>(w * h * 2)) {
        enc = "mono8";
        stride = w;
    } else {
        if (err) {
            char buf[96];
            sprintf_s(buf, "暂不支持的海康像素格式: 0x%X", px);
            *err = buf;
        }
        return HsCommData::HsImage();
    }
    return HsCommData::HsImage::fromRaw(data, w, h, stride, enc, frameId);
}

void __stdcall hikFrameThunk(unsigned char* pData, MV_FRAME_OUT_INFO_EX* pFrameInfo, void* pUser)
{
    Vision::HikCamera* self = reinterpret_cast<Vision::HikCamera*>(pUser);
    if (self) {
        self->onSdkFrame(pData, pFrameInfo);
    }
}

void __stdcall hikExceptionThunk(unsigned int nMsgType, void* pUser)
{
    Vision::HikCamera* self = reinterpret_cast<Vision::HikCamera*>(pUser);
    if (self) {
        self->onSdkException(nMsgType);
    }
}

} // namespace

namespace Vision {

// 构造海康相机实例，初始化临界区
HikCamera::HikCamera()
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
HikCamera::~HikCamera()
{
    close();
    if (m_lockInit) {
        DeleteCriticalSection(&m_lock);
        m_lockInit = false;
    }
}

// 记录统一错误码与错误文本
void HikCamera::setError(CameraErrorCode code, const std::string& msg)
{
    m_errorCode = code;
    m_error = msg;
}

// 未打开时写入错误并返回 false
bool HikCamera::ensureOpen()
{
    if (m_open && m_handle) {
        return true;
    }
    setError(CameraErrorCode::NotOpen, "海康相机未打开");
    return false;
}

// 返回厂商键 hikvision
std::string HikCamera::vendorId() const { return "hikvision"; }
// 返回当前打开的序列号
std::string HikCamera::serialNumber() const { return m_serial; }
// 返回最近一次错误码
CameraErrorCode HikCamera::lastErrorCode() const { return m_errorCode; }
// 返回最近一次错误文本
std::string HikCamera::lastError() const { return m_error; }

// 枚举本机海康相机
std::vector<CameraDeviceInfo> HikCamera::enumerateDevices()
{
    std::vector<CameraDeviceInfo> out;
    MV_CC_DEVICE_INFO_LIST list;
    std::memset(&list, 0, sizeof(list));
    const int ret = MV_CC_EnumDevices(MV_GIGE_DEVICE | MV_USB_DEVICE, &list);
    if (ret != MV_OK || list.nDeviceNum == 0) {
        return out;
    }
    for (unsigned int i = 0; i < list.nDeviceNum; ++i) {
        MV_CC_DEVICE_INFO* d = list.pDeviceInfo[i];
        if (!d) {
            continue;
        }
        CameraDeviceInfo info;
        info.vendorId = "hikvision";
        const char* sn = "";
        const char* model = "";
        if (d->nTLayerType == MV_USB_DEVICE) {
            sn = reinterpret_cast<const char*>(d->SpecialInfo.stUsb3VInfo.chSerialNumber);
            model = reinterpret_cast<const char*>(d->SpecialInfo.stUsb3VInfo.chModelName);
        } else if (d->nTLayerType == MV_GIGE_DEVICE) {
            sn = reinterpret_cast<const char*>(d->SpecialInfo.stGigEInfo.chSerialNumber);
            model = reinterpret_cast<const char*>(d->SpecialInfo.stGigEInfo.chModelName);
        }
        info.serial = sn ? sn : "";
        info.model = model ? model : "";
        info.key = std::string("hikvision:") + info.serial;
        info.title = info.model + " [" + info.serial + "]";
        info.params.insert("vendor", std::string("hikvision"));
        info.params.insert("serialNumber", info.serial);
        info.params.insert("model", info.model);
        info.params.insert("cameraKey", info.key);
        out.push_back(info);
    }
    return out;
}

// 按序列号打开设备，不自动开始取流
bool HikCamera::open(const ParamMap& params)
{
    close();
    m_error.clear();
    m_errorCode = CameraErrorCode::Ok;
    m_serial = params.value("serialNumber").toString();
    if (m_serial.empty()) {
        m_serial = params.value("serial").toString();
    }

    MV_CC_DEVICE_INFO_LIST list;
    std::memset(&list, 0, sizeof(list));
    int ret = MV_CC_EnumDevices(MV_GIGE_DEVICE | MV_USB_DEVICE, &list);
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, "MV_CC_EnumDevices"));
        return false;
    }
    if (list.nDeviceNum == 0) {
        setError(CameraErrorCode::Internal, "未发现海康相机");
        return false;
    }

    MV_CC_DEVICE_INFO* chosen = 0;
    for (unsigned int i = 0; i < list.nDeviceNum; ++i) {
        MV_CC_DEVICE_INFO* info = list.pDeviceInfo[i];
        if (!info) {
            continue;
        }
        const char* sn = 0;
        if (info->nTLayerType == MV_USB_DEVICE) {
            sn = reinterpret_cast<const char*>(info->SpecialInfo.stUsb3VInfo.chSerialNumber);
        } else if (info->nTLayerType == MV_GIGE_DEVICE) {
            sn = reinterpret_cast<const char*>(info->SpecialInfo.stGigEInfo.chSerialNumber);
        }
        if (m_serial.empty()) {
            chosen = info;
            if (sn) {
                m_serial = sn;
            }
            break;
        }
        if (sn && m_serial == sn) {
            chosen = info;
            break;
        }
    }
    if (!chosen) {
        setError(CameraErrorCode::InvalidParameter, "找不到序列号对应的海康相机: " + m_serial);
        return false;
    }

    void* handle = 0;
    ret = MV_CC_CreateHandle(&handle, chosen);
    if (ret != MV_OK || !handle) {
        setError(mapMv(ret), hikErr(ret, "MV_CC_CreateHandle"));
        return false;
    }
    ret = MV_CC_OpenDevice(handle);
    if (ret != MV_OK) {
        MV_CC_DestroyHandle(handle);
        setError(mapMv(ret), hikErr(ret, "MV_CC_OpenDevice"));
        return false;
    }

    // 断线回调；不强制 TriggerMode，不自动 StartGrabbing
    MV_CC_RegisterExceptionCallBack(handle, hikExceptionThunk, this);

    m_handle = handle;
    m_open = true;
    m_grabbing = false;
    m_triggerMode = CameraTriggerMode::Continuous;
    return true;
}

// 停止取流、注销回调并关闭设备
void HikCamera::close()
{
    EnterCriticalSection(&m_lock);
    m_frameCb = 0;
    m_frameUser = 0;
    m_eventCb = 0;
    m_eventUser = 0;
    LeaveCriticalSection(&m_lock);

    if (m_handle) {
        if (m_grabbing) {
            MV_CC_StopGrabbing(m_handle);
            m_grabbing = false;
        }
        MV_CC_RegisterImageCallBackEx(m_handle, 0, 0);
        MV_CC_CloseDevice(m_handle);
        MV_CC_DestroyHandle(m_handle);
        m_handle = 0;
    }
    m_open = false;
}

// 返回是否已打开
bool HikCamera::isOpen() const { return m_open && m_handle; }
// 返回是否正在取流
bool HikCamera::isGrabbing() const { return m_grabbing; }

// 在已持锁时写入触发模式到 MVS
bool HikCamera::applyTriggerModeUnlocked(CameraTriggerMode mode)
{
    int ret = MV_OK;
    if (mode == CameraTriggerMode::Continuous) {
        ret = MV_CC_SetEnumValueByString(m_handle, "TriggerMode", "Off");
        if (ret != MV_OK) {
            setError(mapMv(ret), hikErr(ret, "Set TriggerMode Off"));
            return false;
        }
    } else if (mode == CameraTriggerMode::Software) {
        ret = MV_CC_SetEnumValueByString(m_handle, "TriggerMode", "On");
        if (ret != MV_OK) {
            setError(mapMv(ret), hikErr(ret, "Set TriggerMode On"));
            return false;
        }
        ret = MV_CC_SetEnumValueByString(m_handle, "TriggerSource", "Software");
        if (ret != MV_OK) {
            setError(mapMv(ret), hikErr(ret, "Set TriggerSource Software"));
            return false;
        }
        m_triggerSource = "Software";
    } else {
        ret = MV_CC_SetEnumValueByString(m_handle, "TriggerMode", "On");
        if (ret != MV_OK) {
            setError(mapMv(ret), hikErr(ret, "Set TriggerMode On"));
            return false;
        }
        std::string src = m_triggerSource;
        if (src.empty() || src == "Software") {
            src = "Line1";
        }
        ret = MV_CC_SetEnumValueByString(m_handle, "TriggerSource", src.c_str());
        if (ret != MV_OK) {
            ret = MV_CC_SetEnumValueByString(m_handle, "TriggerSource", "Line0");
            if (ret != MV_OK) {
                setError(mapMv(ret), hikErr(ret, "Set TriggerSource Line"));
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
bool HikCamera::setTriggerMode(CameraTriggerMode mode)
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
bool HikCamera::getTriggerMode(CameraTriggerMode* mode)
{
    if (!mode) {
        setError(CameraErrorCode::InvalidParameter, "mode 为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    MVCC_ENUMVALUE ev;
    std::memset(&ev, 0, sizeof(ev));
    if (MV_CC_GetEnumValue(m_handle, "TriggerMode", &ev) == MV_OK) {
        // 0 通常为 Off；用符号接口更稳
    }
    std::string src;
    MVCC_ENUMENTRY entry;
    std::memset(&entry, 0, sizeof(entry));
    // 用缓存逻辑 + TriggerSource 判定
    MVCC_ENUMVALUE srcEv;
    std::memset(&srcEv, 0, sizeof(srcEv));
    // 优先读符号：通过 GetEnumEntrySymbolic 需要 nValue
    // 简化：读我们设置时的缓存，并用 TriggerMode 数值 0=Off
    if (ev.nCurValue == 0) {
        m_triggerMode = CameraTriggerMode::Continuous;
    } else if (m_triggerSource == "Software") {
        m_triggerMode = CameraTriggerMode::Software;
    } else {
        m_triggerMode = CameraTriggerMode::Hardware;
    }
    *mode = m_triggerMode;
    return true;
}

// 写 TriggerSource 枚举符号
bool HikCamera::setTriggerSource(const std::string& sourceSymbol)
{
    if (!ensureOpen()) {
        return false;
    }
    if (sourceSymbol.empty()) {
        setError(CameraErrorCode::InvalidParameter, "TriggerSource 为空");
        return false;
    }
    const int ret = MV_CC_SetEnumValueByString(m_handle, "TriggerSource", sourceSymbol.c_str());
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, "Set TriggerSource"));
        return false;
    }
    m_triggerSource = sourceSymbol;
    if (sourceSymbol == "Software") {
        m_triggerMode = CameraTriggerMode::Software;
    } else if (m_triggerMode != CameraTriggerMode::Continuous) {
        m_triggerMode = CameraTriggerMode::Hardware;
    }
    return true;
}

// 读 TriggerSource 当前枚举符号
bool HikCamera::getTriggerSource(std::string* sourceSymbol)
{
    if (!sourceSymbol) {
        setError(CameraErrorCode::InvalidParameter, "source 为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    MVCC_ENUMVALUE ev;
    std::memset(&ev, 0, sizeof(ev));
    int ret = MV_CC_GetEnumValue(m_handle, "TriggerSource", &ev);
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, "Get TriggerSource"));
        return false;
    }
    MVCC_ENUMENTRY entry;
    std::memset(&entry, 0, sizeof(entry));
    entry.nValue = ev.nCurValue;
    ret = MV_CC_GetEnumEntrySymbolic(m_handle, "TriggerSource", &entry);
    if (ret != MV_OK) {
        // 回退缓存
        *sourceSymbol = m_triggerSource;
        return !sourceSymbol->empty();
    }
    *sourceSymbol = entry.chSymbolic;
    m_triggerSource = *sourceSymbol;
    return true;
}

// 发送软触发
bool HikCamera::executeSoftwareTrigger()
{
    if (!ensureOpen()) {
        return false;
    }
    const int ret = MV_CC_SetCommandValue(m_handle, "TriggerSoftware");
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, "TriggerSoftware"));
        return false;
    }
    return true;
}

// 开始取流
bool HikCamera::startGrabbing()
{
    if (!ensureOpen()) {
        return false;
    }
    if (m_grabbing) {
        return true;
    }
    EnterCriticalSection(&m_lock);
    if (m_frameCb) {
        const int aret = MV_CC_RegisterImageCallBackEx(m_handle, hikFrameThunk, this);
        if (aret != MV_OK) {
            LeaveCriticalSection(&m_lock);
            setError(mapMv(aret), hikErr(aret, "RegisterImageCallBackEx"));
            return false;
        }
    } else {
        MV_CC_RegisterImageCallBackEx(m_handle, 0, 0);
    }
    LeaveCriticalSection(&m_lock);
    const int ret = MV_CC_StartGrabbing(m_handle);
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, "MV_CC_StartGrabbing"));
        return false;
    }
    m_grabbing = true;
    return true;
}

// 停止取流，保持打开
bool HikCamera::stopGrabbing()
{
    if (!m_handle) {
        m_grabbing = false;
        return true;
    }
    if (!m_grabbing) {
        return true;
    }
    const int ret = MV_CC_StopGrabbing(m_handle);
    m_grabbing = false;
    MV_CC_RegisterImageCallBackEx(m_handle, 0, 0);
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, "MV_CC_StopGrabbing"));
        return false;
    }
    return true;
}

// 同步取一帧
HsCommData::HsImage HikCamera::grab(int64_t frameId, int timeoutMs, std::string* err)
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
    MV_FRAME_OUT_INFO_EX info;
    std::memset(&info, 0, sizeof(info));
    const unsigned int bufSize = 64u * 1024u * 1024u;
    std::vector<unsigned char> buf(bufSize);
    const int to = timeoutMs > 0 ? timeoutMs : 2000;
    int ret = MV_CC_GetOneFrameTimeout(m_handle, buf.data(), bufSize, &info, to);
    if (ret != MV_OK) {
        if (mode == CameraTriggerMode::Software) {
            MV_CC_SetCommandValue(m_handle, "TriggerSoftware");
            ret = MV_CC_GetOneFrameTimeout(m_handle, buf.data(), bufSize, &info, to);
        }
    }
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, "MV_CC_GetOneFrameTimeout"));
        if (err) {
            *err = m_error;
        }
        return HsCommData::HsImage();
    }
    HsCommData::HsImage img = frameToHs(info, buf.data(), frameId, err);
    if (img.isNull()) {
        if (err && err->empty()) {
            *err = "海康帧转换失败";
        }
        setError(CameraErrorCode::Internal, err ? *err : "海康帧转换失败");
    } else {
        m_errorCode = CameraErrorCode::Ok;
        m_error.clear();
    }
    return img;
}

// 注册帧回调，须在 startGrabbing 前调用
bool HikCamera::setFrameCallback(CameraFrameCallback cb, void* user)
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
bool HikCamera::clearFrameCallback()
{
    return setFrameCallback(0, 0);
}

// 注册设备事件回调
bool HikCamera::setEventCallback(CameraEventCallback cb, void* user)
{
    EnterCriticalSection(&m_lock);
    m_eventCb = cb;
    m_eventUser = user;
    LeaveCriticalSection(&m_lock);
    return true;
}

// 清除事件回调
bool HikCamera::clearEventCallback()
{
    return setEventCallback(0, 0);
}

// 配置 MVS 抓取缓冲队列长度
bool HikCamera::setBufferCount(unsigned int count)
{
    if (!ensureOpen()) {
        return false;
    }
    if (m_grabbing) {
        setError(CameraErrorCode::Busy, "取流中不能设置缓冲数");
        return false;
    }
    const int ret = MV_CC_SetImageNodeNum(m_handle, count);
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, "MV_CC_SetImageNodeNum"));
        return false;
    }
    return true;
}

// MVS 帧到达回调入口
void HikCamera::onSdkFrame(unsigned char* data, void* pInfo)
{
    MV_FRAME_OUT_INFO_EX* info = reinterpret_cast<MV_FRAME_OUT_INFO_EX*>(pInfo);
    if (!data || !info) {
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
    HsCommData::HsImage img = frameToHs(*info, data, fid, &err);
    if (!img.isNull()) {
        cb(&img, user);
    }
}

void HikCamera::onSdkException(unsigned int msgType)
{
    CameraEventCallback cb = 0;
    void* user = 0;
    EnterCriticalSection(&m_lock);
    cb = m_eventCb;
    user = m_eventUser;
    LeaveCriticalSection(&m_lock);

    if (msgType == MV_EXCEPTION_DEV_DISCONNECT) {
        m_grabbing = false;
        m_open = false;
        setError(CameraErrorCode::Disconnected, "海康设备断开");
        if (cb) {
            cb(static_cast<int>(CameraEventCode::Disconnected), "device disconnect", user);
        }
        if (m_handle) {
            void* h = m_handle;
            m_handle = 0;
            MV_CC_RegisterImageCallBackEx(h, 0, 0);
            MV_CC_CloseDevice(h);
            MV_CC_DestroyHandle(h);
        }
    } else if (cb) {
        char buf[64];
        sprintf_s(buf, "exception 0x%X", msgType);
        cb(static_cast<int>(CameraEventCode::Error), buf, user);
    }
}

// 按节点名读 GenICam 整型特征
bool HikCamera::getFeatureInt(const char* name, int64_t* value)
{
    if (!name || !value) {
        setError(CameraErrorCode::InvalidParameter, "参数为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    MVCC_INTVALUE_EX v;
    std::memset(&v, 0, sizeof(v));
    const int ret = MV_CC_GetIntValueEx(m_handle, name, &v);
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, name));
        return false;
    }
    *value = v.nCurValue;
    return true;
}

// 按节点名写 GenICam 整型特征
bool HikCamera::setFeatureInt(const char* name, int64_t value)
{
    if (!name) {
        setError(CameraErrorCode::InvalidParameter, "name 为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    const int ret = MV_CC_SetIntValueEx(m_handle, name, value);
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, name));
        return false;
    }
    return true;
}

// 读 GenICam 整型节点的合法取值区间
bool HikCamera::getFeatureIntRange(const char* name, int64_t* minV, int64_t* maxV)
{
    if (!name || !minV || !maxV) {
        setError(CameraErrorCode::InvalidParameter, "参数为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    MVCC_INTVALUE_EX v;
    std::memset(&v, 0, sizeof(v));
    const int ret = MV_CC_GetIntValueEx(m_handle, name, &v);
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, name));
        return false;
    }
    *minV = v.nMin;
    *maxV = v.nMax;
    return true;
}

// 按节点名读 GenICam 浮点特征
bool HikCamera::getFeatureFloat(const char* name, double* value)
{
    if (!name || !value) {
        setError(CameraErrorCode::InvalidParameter, "参数为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    MVCC_FLOATVALUE v;
    std::memset(&v, 0, sizeof(v));
    const int ret = MV_CC_GetFloatValue(m_handle, name, &v);
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, name));
        return false;
    }
    *value = static_cast<double>(v.fCurValue);
    return true;
}

// 按节点名写 GenICam 浮点特征
bool HikCamera::setFeatureFloat(const char* name, double value)
{
    if (!name) {
        setError(CameraErrorCode::InvalidParameter, "name 为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    const int ret = MV_CC_SetFloatValue(m_handle, name, static_cast<float>(value));
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, name));
        return false;
    }
    return true;
}

// 读 GenICam 浮点节点的合法取值区间
bool HikCamera::getFeatureFloatRange(const char* name, double* minV, double* maxV)
{
    if (!name || !minV || !maxV) {
        setError(CameraErrorCode::InvalidParameter, "参数为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    MVCC_FLOATVALUE v;
    std::memset(&v, 0, sizeof(v));
    const int ret = MV_CC_GetFloatValue(m_handle, name, &v);
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, name));
        return false;
    }
    *minV = static_cast<double>(v.fMin);
    *maxV = static_cast<double>(v.fMax);
    return true;
}

// 按节点名读 GenICam 布尔特征
bool HikCamera::getFeatureBool(const char* name, bool* value)
{
    if (!name || !value) {
        setError(CameraErrorCode::InvalidParameter, "参数为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    const int ret = MV_CC_GetBoolValue(m_handle, name, value);
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, name));
        return false;
    }
    return true;
}

// 按节点名写 GenICam 布尔特征
bool HikCamera::setFeatureBool(const char* name, bool value)
{
    if (!name) {
        setError(CameraErrorCode::InvalidParameter, "name 为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    const int ret = MV_CC_SetBoolValue(m_handle, name, value);
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, name));
        return false;
    }
    return true;
}

// 按节点名读 GenICam 枚举当前符号
bool HikCamera::getFeatureEnum(const char* name, std::string* symbol)
{
    if (!name || !symbol) {
        setError(CameraErrorCode::InvalidParameter, "参数为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    MVCC_ENUMVALUE ev;
    std::memset(&ev, 0, sizeof(ev));
    int ret = MV_CC_GetEnumValue(m_handle, name, &ev);
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, name));
        return false;
    }
    MVCC_ENUMENTRY entry;
    std::memset(&entry, 0, sizeof(entry));
    entry.nValue = ev.nCurValue;
    ret = MV_CC_GetEnumEntrySymbolic(m_handle, name, &entry);
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, name));
        return false;
    }
    *symbol = entry.chSymbolic;
    return true;
}

// 按节点名写 GenICam 枚举符号
bool HikCamera::setFeatureEnum(const char* name, const char* symbol)
{
    if (!name || !symbol) {
        setError(CameraErrorCode::InvalidParameter, "参数为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    const int ret = MV_CC_SetEnumValueByString(m_handle, name, symbol);
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, name));
        return false;
    }
    return true;
}

// 按节点名读 GenICam 字符串特征
bool HikCamera::getFeatureString(const char* name, std::string* value)
{
    if (!name || !value) {
        setError(CameraErrorCode::InvalidParameter, "参数为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    MVCC_STRINGVALUE v;
    std::memset(&v, 0, sizeof(v));
    const int ret = MV_CC_GetStringValue(m_handle, name, &v);
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, name));
        return false;
    }
    *value = v.chCurValue;
    return true;
}

// 按节点名写 GenICam 字符串特征
bool HikCamera::setFeatureString(const char* name, const char* value)
{
    if (!name || !value) {
        setError(CameraErrorCode::InvalidParameter, "参数为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    const int ret = MV_CC_SetStringValue(m_handle, name, value);
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, name));
        return false;
    }
    return true;
}

// 触发 GenICam Command 节点一次
bool HikCamera::executeCommand(const char* name)
{
    if (!name) {
        setError(CameraErrorCode::InvalidParameter, "name 为空");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    const int ret = MV_CC_SetCommandValue(m_handle, name);
    if (ret != MV_OK) {
        setError(mapMv(ret), hikErr(ret, name));
        return false;
    }
    return true;
}

// 读 ExposureTime（微秒）到 us
bool HikCamera::getExposure(double* us) { return getFeatureFloat("ExposureTime", us); }
// 写 ExposureTime（微秒）
bool HikCamera::setExposure(double us) { return setFeatureFloat("ExposureTime", us); }
// 读 ExposureTime 合法区间（微秒）
bool HikCamera::getExposureRange(double* minUs, double* maxUs) { return getFeatureFloatRange("ExposureTime", minUs, maxUs); }
// 读 Gain 当前值
bool HikCamera::getGain(double* gain) { return getFeatureFloat("Gain", gain); }
// 写 Gain 节点
bool HikCamera::setGain(double gain) { return setFeatureFloat("Gain", gain); }
// 读 Gain 合法取值区间
bool HikCamera::getGainRange(double* minGain, double* maxGain) { return getFeatureFloatRange("Gain", minGain, maxGain); }
// 读 AcquisitionFrameRate 当前值
bool HikCamera::getFrameRate(double* fps)
{
    if (!getFeatureFloat("AcquisitionFrameRate", fps)) {
        return getFeatureFloat("ResultingFrameRate", fps);
    }
    return true;
}
// 写 AcquisitionFrameRate
bool HikCamera::setFrameRate(double fps) { return setFeatureFloat("AcquisitionFrameRate", fps); }
// 读 Width 节点
bool HikCamera::getWidth(int64_t* w) { return getFeatureInt("Width", w); }
// 读 Height 节点
bool HikCamera::getHeight(int64_t* h) { return getFeatureInt("Height", h); }
// 写 Width 节点
bool HikCamera::setWidth(int64_t w) { return setFeatureInt("Width", w); }
// 写 Height 节点
bool HikCamera::setHeight(int64_t h) { return setFeatureInt("Height", h); }
// 读 OffsetX 节点
bool HikCamera::getOffsetX(int64_t* x) { return getFeatureInt("OffsetX", x); }
// 读 OffsetY 节点
bool HikCamera::getOffsetY(int64_t* y) { return getFeatureInt("OffsetY", y); }
// 写 OffsetX 节点
bool HikCamera::setOffsetX(int64_t x) { return setFeatureInt("OffsetX", x); }
// 写 OffsetY 节点
bool HikCamera::setOffsetY(int64_t y) { return setFeatureInt("OffsetY", y); }
// 读 PixelFormat 当前枚举符号
bool HikCamera::getPixelFormat(std::string* symbol) { return getFeatureEnum("PixelFormat", symbol); }
// 写 PixelFormat 枚举符号
bool HikCamera::setPixelFormat(const std::string& symbol) { return setFeatureEnum("PixelFormat", symbol.c_str()); }

}
