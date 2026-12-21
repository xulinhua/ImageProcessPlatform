/**
 * @file BaslerCamera.cpp
 * @brief BaslerCamera 实现
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "BaslerCamera.h"

#include <pylon/PylonIncludes.h>
#include <pylon/ImageFormatConverter.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

std::atomic<int> g_pylonRef{0};

void pylonAddRef()
{
    if (g_pylonRef.fetch_add(1) == 0) {
        Pylon::PylonInitialize();
    }
}

void pylonRelease()
{
    const int left = g_pylonRef.fetch_sub(1) - 1;
    if (left == 0) {
        Pylon::PylonTerminate();
    } else if (left < 0) {
        g_pylonRef.store(0);
    }
}

bool isBaslerDevice(const Pylon::CDeviceInfo& info)
{
    const GenICam::gcstring vendor = info.GetVendorName();
    std::string v(vendor.c_str());
    for (size_t i = 0; i < v.size(); ++i) {
        if (v[i] >= 'A' && v[i] <= 'Z') {
            v[i] = static_cast<char>(v[i] - 'A' + 'a');
        }
    }
    return v.find("basler") != std::string::npos;
}

std::string pylonErr(const char* what, const Pylon::GenericException& e)
{
    char buf[512];
    sprintf_s(buf, "%s failed: %s", what ? what : "pylon", e.GetDescription());
    return std::string(buf);
}

std::string pylonErr(const char* what)
{
    char buf[160];
    sprintf_s(buf, "%s failed", what ? what : "pylon");
    return std::string(buf);
}

GenApi::INodeMap& nodeMap(Pylon::CInstantCamera* cam)
{
    return cam->GetNodeMap();
}

bool setEnumSymbol(Pylon::CInstantCamera* cam, const char* name, const char* symbol, std::string* err)
{
    try {
        Pylon::CEnumParameter p(nodeMap(cam), name);
        if (!p.IsWritable()) {
            if (err) {
                *err = std::string(name) + " not writable";
            }
            return false;
        }
        p.SetValue(symbol);
        return true;
    } catch (const Pylon::GenericException& e) {
        if (err) {
            *err = pylonErr(name, e);
        }
        return false;
    }
}

bool getEnumSymbol(Pylon::CInstantCamera* cam, const char* name, std::string* symbol, std::string* err)
{
    try {
        Pylon::CEnumParameter p(nodeMap(cam), name);
        if (!p.IsReadable()) {
            if (err) {
                *err = std::string(name) + " not readable";
            }
            return false;
        }
        *symbol = p.GetValue().c_str();
        return true;
    } catch (const Pylon::GenericException& e) {
        if (err) {
            *err = pylonErr(name, e);
        }
        return false;
    }
}

HsCommData::HsImage grabResultToHs(const Pylon::CGrabResultPtr& ptr, int64_t frameId, std::string* err)
{
    if (!ptr || !ptr->GrabSucceeded()) {
        if (err) {
            if (ptr) {
                char buf[256];
                sprintf_s(buf, "Basler grab failed: %s", ptr->GetErrorDescription().c_str());
                *err = buf;
            } else {
                *err = "Basler grab result null";
            }
        }
        return HsCommData::HsImage();
    }

    const int w = static_cast<int>(ptr->GetWidth());
    const int h = static_cast<int>(ptr->GetHeight());
    if (w <= 0 || h <= 0) {
        if (err) {
            *err = "Basler frame size invalid";
        }
        return HsCommData::HsImage();
    }

    const Pylon::EPixelType px = ptr->GetPixelType();
    if (px == Pylon::PixelType_Mono8) {
        const unsigned char* data = reinterpret_cast<const unsigned char*>(ptr->GetBuffer());
        return HsCommData::HsImage::fromRaw(data, w, h, w, "mono8", frameId);
    }
    if (px == Pylon::PixelType_BGR8packed) {
        const unsigned char* data = reinterpret_cast<const unsigned char*>(ptr->GetBuffer());
        return HsCommData::HsImage::fromRaw(data, w, h, w * 3, "bgr8", frameId);
    }
    if (px == Pylon::PixelType_RGB8packed) {
        const unsigned char* data = reinterpret_cast<const unsigned char*>(ptr->GetBuffer());
        return HsCommData::HsImage::fromRaw(data, w, h, w * 3, "rgb8", frameId);
    }

    try {
        Pylon::CImageFormatConverter conv;
        conv.OutputPixelFormat = Pylon::PixelType_BGR8packed;
        Pylon::CPylonImage image;
        conv.Convert(image, ptr);
        const unsigned char* data = reinterpret_cast<const unsigned char*>(image.GetBuffer());
        const int stride = w * 3;
        return HsCommData::HsImage::fromRaw(data, w, h, stride, "bgr8", frameId);
    } catch (const Pylon::GenericException& e) {
        if (err) {
            *err = pylonErr("ImageFormatConverter", e);
        }
        return HsCommData::HsImage();
    }
}

class BaslerImageHandler : public Pylon::CImageEventHandler {
public:
    explicit BaslerImageHandler(Vision::BaslerCamera* owner)
        : m_owner(owner)
    {
    }

    virtual void OnImageGrabbed(Pylon::CInstantCamera& /*camera*/, const Pylon::CGrabResultPtr& ptrGrabResult)
    {
        if (m_owner) {
            // CGrabResultPtr is temporary; pass address of local smart pointer copy via heap copy
            Pylon::CGrabResultPtr* heapPtr = new Pylon::CGrabResultPtr(ptrGrabResult);
            m_owner->onSdkImage(heapPtr);
            delete heapPtr;
        }
    }

private:
    Vision::BaslerCamera* m_owner;
};

class BaslerConfigHandler : public Pylon::CConfigurationEventHandler {
public:
    explicit BaslerConfigHandler(Vision::BaslerCamera* owner)
        : m_owner(owner)
    {
    }

    virtual void OnOpened(Pylon::CInstantCamera& /*camera*/)
    {
    }

    virtual void OnCameraDeviceRemoved(Pylon::CInstantCamera& /*camera*/)
    {
        if (m_owner) {
            m_owner->onSdkDeviceRemoved();
        }
    }

private:
    Vision::BaslerCamera* m_owner;
};

} // namespace

namespace Vision {

// 构造 Basler 相机实例，初始化临界区
BaslerCamera::BaslerCamera()
    : m_camera(0)
    , m_imageHandler(0)
    , m_configHandler(0)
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
BaslerCamera::~BaslerCamera()
{
    close();
    if (m_lockInit) {
        DeleteCriticalSection(&m_lock);
        m_lockInit = false;
    }
}
// 确保 Pylon 运行时已初始化（进程内一次）
bool BaslerCamera::ensurePylon()
{
    try {
        pylonAddRef();
        return true;
    } catch (...) {
        setError(CameraErrorCode::Internal, "PylonInitialize failed");
        return false;
    }
}

// 记录统一错误码与错误文本
void BaslerCamera::setError(CameraErrorCode code, const std::string& msg)
{
    m_errorCode = code;
    m_error = msg;
}

// 未打开时写入错误并返回 false
bool BaslerCamera::ensureOpen()
{
    if (m_open && m_camera && m_camera->IsOpen()) {
        return true;
    }
    setError(CameraErrorCode::NotOpen, "Basler camera not open");
    return false;
}

// 返回厂商键 basler
std::string BaslerCamera::vendorId() const
{
    return "basler";
}

// 返回当前打开的序列号
std::string BaslerCamera::serialNumber() const
{
    return m_serial;
}

// 返回最近一次错误码
CameraErrorCode BaslerCamera::lastErrorCode() const
{
    return m_errorCode;
}

// 返回最近一次错误文本
std::string BaslerCamera::lastError() const
{
    return m_error;
}

// 枚举本机 Basler 相机
std::vector<CameraDeviceInfo> BaslerCamera::enumerateDevices()
{
    std::vector<CameraDeviceInfo> out;
    try {
        pylonAddRef();
        Pylon::DeviceInfoList_t devices;
        const size_t n = Pylon::CTlFactory::GetInstance().EnumerateDevices(devices);
        for (size_t i = 0; i < n; ++i) {
            const Pylon::CDeviceInfo& d = devices[i];
            if (!isBaslerDevice(d)) {
                continue;
            }
            CameraDeviceInfo info;
            info.vendorId = "basler";
            info.serial = d.GetSerialNumber().c_str();
            info.model = d.GetModelName().c_str();
            info.key = std::string("basler:") + info.serial;
            info.title = info.model + " [" + info.serial + "]";
            info.params.insert("vendor", std::string("basler"));
            info.params.insert("serialNumber", info.serial);
            info.params.insert("model", info.model);
            info.params.insert("vendorName", std::string(d.GetVendorName().c_str()));
            info.params.insert("cameraKey", info.key);
            out.push_back(info);
        }
        pylonRelease();
    } catch (const Pylon::GenericException&) {
        pylonRelease();
    } catch (...) {
        pylonRelease();
    }
    return out;
}

// 按序列号打开设备，不自动开始取流
bool BaslerCamera::open(const ParamMap& params)
{
    close();
    m_error.clear();
    m_errorCode = CameraErrorCode::Ok;
    if (!ensurePylon()) {
        return false;
    }

    m_serial = params.value("serialNumber").toString();
    if (m_serial.empty()) {
        m_serial = params.value("serial").toString();
    }

    try {
        Pylon::DeviceInfoList_t devices;
        Pylon::CTlFactory& factory = Pylon::CTlFactory::GetInstance();
        factory.EnumerateDevices(devices);
        Pylon::CDeviceInfo selected;
        bool found = false;
        for (size_t i = 0; i < devices.size(); ++i) {
            if (!isBaslerDevice(devices[i])) {
                continue;
            }
            if (!m_serial.empty()) {
                if (m_serial == devices[i].GetSerialNumber().c_str()) {
                    selected = devices[i];
                    found = true;
                    break;
                }
            } else {
                selected = devices[i];
                m_serial = devices[i].GetSerialNumber().c_str();
                found = true;
                break;
            }
        }
        if (!found) {
            setError(CameraErrorCode::InvalidParameter,
                     m_serial.empty() ? "No Basler camera found" : ("Basler serial not found: " + m_serial));
            pylonRelease();
            return false;
        }

        m_camera = new Pylon::CInstantCamera();
        BaslerConfigHandler* cfg = new BaslerConfigHandler(this);
        m_configHandler = cfg;
        m_camera->RegisterConfiguration(cfg, Pylon::RegistrationMode_ReplaceAll, Pylon::Cleanup_Delete);

        BaslerImageHandler* img = new BaslerImageHandler(this);
        m_imageHandler = img;
        m_camera->RegisterImageEventHandler(img, Pylon::RegistrationMode_ReplaceAll, Pylon::Cleanup_Delete);

        m_camera->Attach(factory.CreateDevice(selected));
        m_camera->Open();

        m_open = true;
        m_grabbing = false;
        m_triggerMode = CameraTriggerMode::Continuous;
        m_errorCode = CameraErrorCode::Ok;
        m_error.clear();
        return true;
    } catch (const Pylon::GenericException& e) {
        setError(CameraErrorCode::AccessDenied, pylonErr("Basler open", e));
        if (m_camera) {
            try {
                if (m_camera->IsOpen()) {
                    m_camera->Close();
                }
            } catch (...) {
            }
            try {
                if (m_camera->IsPylonDeviceAttached()) {
                    m_camera->DestroyDevice();
                }
            } catch (...) {
            }
            try {
                delete m_camera;
            } catch (...) {
            }
            m_camera = 0;
            m_imageHandler = 0;
            m_configHandler = 0;
        }
        pylonRelease();
        m_open = false;
        return false;
    } catch (const std::exception& e) {
        setError(CameraErrorCode::Internal, std::string("Basler open failed: ") + e.what());
        if (m_camera) {
            try { delete m_camera; } catch (...) {}
            m_camera = 0;
            m_imageHandler = 0;
            m_configHandler = 0;
        }
        pylonRelease();
        m_open = false;
        return false;
    } catch (...) {
        setError(CameraErrorCode::AccessDenied, "Basler open failed: camera busy or unknown error");
        if (m_camera) {
            try { delete m_camera; } catch (...) {}
            m_camera = 0;
            m_imageHandler = 0;
            m_configHandler = 0;
        }
        pylonRelease();
        m_open = false;
        return false;
    }
}

// 停止取流、注销回调并关闭设备
void BaslerCamera::close()
{
    EnterCriticalSection(&m_lock);
    m_frameCb = 0;
    m_frameUser = 0;
    m_eventCb = 0;
    m_eventUser = 0;
    LeaveCriticalSection(&m_lock);

    if (m_camera) {
        try {
            if (m_camera->IsGrabbing()) {
                m_camera->StopGrabbing();
            }
        } catch (...) {
        }
        m_grabbing = false;
        try {
            if (m_camera->IsOpen()) {
                m_camera->Close();
            }
        } catch (...) {
        }
        try {
            if (m_camera->IsPylonDeviceAttached()) {
                m_camera->DestroyDevice();
            }
        } catch (...) {
        }
        delete m_camera;
        m_camera = 0;
        m_imageHandler = 0;
        m_configHandler = 0;
        pylonRelease();
    }
    m_open = false;
    m_grabbing = false;
}

// 返回是否已打开
bool BaslerCamera::isOpen() const
{
    return m_open && m_camera && m_camera->IsOpen();
}

// 返回是否正在取流
bool BaslerCamera::isGrabbing() const
{
    return m_grabbing;
}

// 在已持锁时写入触发模式到 pylon
bool BaslerCamera::applyTriggerModeUnlocked(CameraTriggerMode mode)
{
    std::string err;
    if (mode == CameraTriggerMode::Continuous) {
        if (!setEnumSymbol(m_camera, "TriggerMode", "Off", &err)) {
            setError(CameraErrorCode::Internal, err);
            return false;
        }
    } else if (mode == CameraTriggerMode::Software) {
        if (!setEnumSymbol(m_camera, "TriggerMode", "On", &err)) {
            setError(CameraErrorCode::Internal, err);
            return false;
        }
        if (!setEnumSymbol(m_camera, "TriggerSource", "Software", &err)) {
            setError(CameraErrorCode::Internal, err);
            return false;
        }
        m_triggerSource = "Software";
    } else {
        if (!setEnumSymbol(m_camera, "TriggerMode", "On", &err)) {
            setError(CameraErrorCode::Internal, err);
            return false;
        }
        std::string src = m_triggerSource;
        if (src.empty() || src == "Software") {
            src = "Line1";
        }
        if (!setEnumSymbol(m_camera, "TriggerSource", src.c_str(), &err)) {
            if (!setEnumSymbol(m_camera, "TriggerSource", "Line0", &err)) {
                setError(CameraErrorCode::Internal, err);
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
bool BaslerCamera::setTriggerMode(CameraTriggerMode mode)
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
bool BaslerCamera::getTriggerMode(CameraTriggerMode* mode)
{
    if (!mode) {
        setError(CameraErrorCode::InvalidParameter, "mode is null");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    std::string tm;
    std::string err;
    if (!getEnumSymbol(m_camera, "TriggerMode", &tm, &err)) {
        setError(CameraErrorCode::Internal, err);
        return false;
    }
    if (tm == "Off") {
        m_triggerMode = CameraTriggerMode::Continuous;
    } else {
        std::string src;
        if (getEnumSymbol(m_camera, "TriggerSource", &src, &err)) {
            m_triggerSource = src;
            if (src == "Software") {
                m_triggerMode = CameraTriggerMode::Software;
            } else {
                m_triggerMode = CameraTriggerMode::Hardware;
            }
        }
    }
    *mode = m_triggerMode;
    return true;
}

// 写 TriggerSource 枚举符号
bool BaslerCamera::setTriggerSource(const std::string& sourceSymbol)
{
    if (!ensureOpen()) {
        return false;
    }
    std::string err;
    if (!setEnumSymbol(m_camera, "TriggerSource", sourceSymbol.c_str(), &err)) {
        setError(CameraErrorCode::Internal, err);
        return false;
    }
    m_triggerSource = sourceSymbol;
    return true;
}

// 读 TriggerSource 当前枚举符号
bool BaslerCamera::getTriggerSource(std::string* sourceSymbol)
{
    if (!sourceSymbol) {
        setError(CameraErrorCode::InvalidParameter, "sourceSymbol is null");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    std::string err;
    if (!getEnumSymbol(m_camera, "TriggerSource", sourceSymbol, &err)) {
        setError(CameraErrorCode::Internal, err);
        return false;
    }
    m_triggerSource = *sourceSymbol;
    return true;
}

// 发送软触发
bool BaslerCamera::executeSoftwareTrigger()
{
    if (!ensureOpen()) {
        return false;
    }
    try {
        if (m_camera->CanWaitForFrameTriggerReady()) {
            m_camera->WaitForFrameTriggerReady(1000, Pylon::TimeoutHandling_Return);
        }
        m_camera->ExecuteSoftwareTrigger();
        return true;
    } catch (const Pylon::GenericException& e) {
        try {
            Pylon::CCommandParameter(nodeMap(m_camera), "TriggerSoftware").Execute();
            return true;
        } catch (const Pylon::GenericException& e2) {
            setError(CameraErrorCode::Internal, pylonErr("TriggerSoftware", e2));
            (void)e;
            return false;
        }
    }
}

// 开始取流
bool BaslerCamera::startGrabbing()
{
    if (!ensureOpen()) {
        return false;
    }
    if (m_grabbing) {
        return true;
    }
    try {
        EnterCriticalSection(&m_lock);
        const bool hasCb = (m_frameCb != 0);
        LeaveCriticalSection(&m_lock);
        if (hasCb) {
            m_camera->StartGrabbing(Pylon::GrabStrategy_OneByOne, Pylon::GrabLoop_ProvidedByInstantCamera);
        } else {
            m_camera->StartGrabbing(Pylon::GrabStrategy_OneByOne, Pylon::GrabLoop_ProvidedByUser);
        }
        m_grabbing = true;
        return true;
    } catch (const Pylon::GenericException& e) {
        setError(CameraErrorCode::Internal, pylonErr("StartGrabbing", e));
        return false;
    }
}

// 停止取流，保持打开
bool BaslerCamera::stopGrabbing()
{
    if (!m_camera) {
        m_grabbing = false;
        return true;
    }
    if (!m_grabbing) {
        return true;
    }
    try {
        if (m_camera->IsGrabbing()) {
            m_camera->StopGrabbing();
        }
        m_grabbing = false;
        return true;
    } catch (const Pylon::GenericException& e) {
        m_grabbing = false;
        setError(CameraErrorCode::Internal, pylonErr("StopGrabbing", e));
        return false;
    }
}

// 同步取一帧
HsCommData::HsImage BaslerCamera::grab(int64_t frameId, int timeoutMs, std::string* err)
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
        setError(CameraErrorCode::Busy, "Frame callback registered; sync grab is mutually exclusive");
        if (err) {
            *err = m_error;
        }
        return HsCommData::HsImage();
    }
    if (!m_grabbing) {
        setError(CameraErrorCode::Busy, "Not startGrabbing");
        if (err) {
            *err = m_error;
        }
        return HsCommData::HsImage();
    }

    const int to = timeoutMs > 0 ? timeoutMs : 2000;
    try {
        Pylon::CGrabResultPtr ptr;
        bool ok = m_camera->RetrieveResult(to, ptr, Pylon::TimeoutHandling_Return);
        if (!ok || !ptr || !ptr->GrabSucceeded()) {
            if (mode == CameraTriggerMode::Software) {
                executeSoftwareTrigger();
                ok = m_camera->RetrieveResult(to, ptr, Pylon::TimeoutHandling_Return);
            }
        }
        if (!ok || !ptr) {
            setError(CameraErrorCode::Timeout, "Basler RetrieveResult timeout");
            if (err) {
                *err = m_error;
            }
            return HsCommData::HsImage();
        }
        HsCommData::HsImage img = grabResultToHs(ptr, frameId, err);
        if (img.isNull()) {
            setError(CameraErrorCode::Internal, err && !err->empty() ? *err : "Basler frame convert failed");
        } else {
            m_errorCode = CameraErrorCode::Ok;
            m_error.clear();
        }
        return img;
    } catch (const Pylon::GenericException& e) {
        setError(CameraErrorCode::Internal, pylonErr("RetrieveResult", e));
        if (err) {
            *err = m_error;
        }
        return HsCommData::HsImage();
    }
}

// 注册帧回调，须在 startGrabbing 前调用
bool BaslerCamera::setFrameCallback(CameraFrameCallback cb, void* user)
{
    if (!ensureOpen()) {
        return false;
    }
    if (m_grabbing) {
        setError(CameraErrorCode::Busy, "Cannot change frame callback while grabbing");
        return false;
    }
    EnterCriticalSection(&m_lock);
    m_frameCb = cb;
    m_frameUser = user;
    LeaveCriticalSection(&m_lock);
    return true;
}

// 清除帧回调
bool BaslerCamera::clearFrameCallback()
{
    return setFrameCallback(0, 0);
}

// 注册设备事件回调
bool BaslerCamera::setEventCallback(CameraEventCallback cb, void* user)
{
    EnterCriticalSection(&m_lock);
    m_eventCb = cb;
    m_eventUser = user;
    LeaveCriticalSection(&m_lock);
    return true;
}

// 清除事件回调
bool BaslerCamera::clearEventCallback()
{
    return setEventCallback(0, 0);
}

// 配置 Pylon 抓取缓冲队列长度
bool BaslerCamera::setBufferCount(unsigned int count)
{
    if (!ensureOpen()) {
        return false;
    }
    if (m_grabbing) {
        setError(CameraErrorCode::Busy, "Cannot set buffer count while grabbing");
        return false;
    }
    try {
        m_camera->MaxNumBuffer = count;
        return true;
    } catch (const Pylon::GenericException& e) {
        setError(CameraErrorCode::Unsupported, pylonErr("MaxNumBuffer", e));
        return false;
    }
}
// Pylon 图像回调：把 GrabResult 转成帧并上抛
void BaslerCamera::onSdkImage(void* grabResultPtr)
{
    Pylon::CGrabResultPtr* pptr = reinterpret_cast<Pylon::CGrabResultPtr*>(grabResultPtr);
    if (!pptr) {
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
    std::string convErr;
    HsCommData::HsImage img = grabResultToHs(*pptr, fid, &convErr);
    if (!img.isNull()) {
        cb(&img, user);
    }
}
// Pylon 设备移除回调：标记断线并通知上层
void BaslerCamera::onSdkDeviceRemoved()
{
    CameraEventCallback cb = 0;
    void* user = 0;
    EnterCriticalSection(&m_lock);
    cb = m_eventCb;
    user = m_eventUser;
    LeaveCriticalSection(&m_lock);

    m_grabbing = false;
    m_open = false;
    setError(CameraErrorCode::Disconnected, "Basler device removed");
    if (cb) {
        cb(static_cast<int>(CameraEventCode::Disconnected), "device removed", user);
    }
}

// 按节点名读 GenICam 整型特征
bool BaslerCamera::getFeatureInt(const char* name, int64_t* value)
{
    if (!name || !value) {
        setError(CameraErrorCode::InvalidParameter, "null argument");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    try {
        Pylon::CIntegerParameter p(nodeMap(m_camera), name);
        *value = p.GetValue();
        return true;
    } catch (const Pylon::GenericException& e) {
        setError(CameraErrorCode::Internal, pylonErr(name, e));
        return false;
    }
}

// 按节点名写 GenICam 整型特征
bool BaslerCamera::setFeatureInt(const char* name, int64_t value)
{
    if (!name) {
        setError(CameraErrorCode::InvalidParameter, "name is null");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    try {
        Pylon::CIntegerParameter p(nodeMap(m_camera), name);
        p.SetValue(value);
        return true;
    } catch (const Pylon::GenericException& e) {
        setError(CameraErrorCode::Internal, pylonErr(name, e));
        return false;
    }
}

// 读 GenICam 整型节点的合法取值区间
bool BaslerCamera::getFeatureIntRange(const char* name, int64_t* minV, int64_t* maxV)
{
    if (!name || !minV || !maxV) {
        setError(CameraErrorCode::InvalidParameter, "null argument");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    try {
        Pylon::CIntegerParameter p(nodeMap(m_camera), name);
        *minV = p.GetMin();
        *maxV = p.GetMax();
        return true;
    } catch (const Pylon::GenericException& e) {
        setError(CameraErrorCode::Internal, pylonErr(name, e));
        return false;
    }
}

// 按节点名读 GenICam 浮点特征
bool BaslerCamera::getFeatureFloat(const char* name, double* value)
{
    if (!name || !value) {
        setError(CameraErrorCode::InvalidParameter, "null argument");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    try {
        Pylon::CFloatParameter p(nodeMap(m_camera), name);
        *value = p.GetValue();
        return true;
    } catch (const Pylon::GenericException&) {
        try {
            Pylon::CIntegerParameter p(nodeMap(m_camera), name);
            *value = static_cast<double>(p.GetValue());
            return true;
        } catch (const Pylon::GenericException& e2) {
            setError(CameraErrorCode::Internal, pylonErr(name, e2));
            return false;
        }
    }
}

// 按节点名写 GenICam 浮点特征
bool BaslerCamera::setFeatureFloat(const char* name, double value)
{
    if (!name) {
        setError(CameraErrorCode::InvalidParameter, "name is null");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    try {
        Pylon::CFloatParameter p(nodeMap(m_camera), name);
        p.SetValue(value);
        return true;
    } catch (const Pylon::GenericException&) {
        try {
            Pylon::CIntegerParameter p(nodeMap(m_camera), name);
            p.SetValue(static_cast<int64_t>(value));
            return true;
        } catch (const Pylon::GenericException& e2) {
            setError(CameraErrorCode::Internal, pylonErr(name, e2));
            return false;
        }
    }
}

// 读 GenICam 浮点节点的合法取值区间
bool BaslerCamera::getFeatureFloatRange(const char* name, double* minV, double* maxV)
{
    if (!name || !minV || !maxV) {
        setError(CameraErrorCode::InvalidParameter, "null argument");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    try {
        Pylon::CFloatParameter p(nodeMap(m_camera), name);
        *minV = p.GetMin();
        *maxV = p.GetMax();
        return true;
    } catch (const Pylon::GenericException&) {
        try {
            Pylon::CIntegerParameter p(nodeMap(m_camera), name);
            *minV = static_cast<double>(p.GetMin());
            *maxV = static_cast<double>(p.GetMax());
            return true;
        } catch (const Pylon::GenericException& e2) {
            setError(CameraErrorCode::Internal, pylonErr(name, e2));
            return false;
        }
    }
}

// 按节点名读 GenICam 布尔特征
bool BaslerCamera::getFeatureBool(const char* name, bool* value)
{
    if (!name || !value) {
        setError(CameraErrorCode::InvalidParameter, "null argument");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    try {
        Pylon::CBooleanParameter p(nodeMap(m_camera), name);
        *value = p.GetValue();
        return true;
    } catch (const Pylon::GenericException& e) {
        setError(CameraErrorCode::Internal, pylonErr(name, e));
        return false;
    }
}

// 按节点名写 GenICam 布尔特征
bool BaslerCamera::setFeatureBool(const char* name, bool value)
{
    if (!name) {
        setError(CameraErrorCode::InvalidParameter, "name is null");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    try {
        Pylon::CBooleanParameter p(nodeMap(m_camera), name);
        p.SetValue(value);
        return true;
    } catch (const Pylon::GenericException& e) {
        setError(CameraErrorCode::Internal, pylonErr(name, e));
        return false;
    }
}

// 按节点名读 GenICam 枚举当前符号
bool BaslerCamera::getFeatureEnum(const char* name, std::string* symbol)
{
    if (!name || !symbol) {
        setError(CameraErrorCode::InvalidParameter, "null argument");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    std::string err;
    if (!getEnumSymbol(m_camera, name, symbol, &err)) {
        setError(CameraErrorCode::Internal, err);
        return false;
    }
    return true;
}

// 按节点名写 GenICam 枚举符号
bool BaslerCamera::setFeatureEnum(const char* name, const char* symbol)
{
    if (!name || !symbol) {
        setError(CameraErrorCode::InvalidParameter, "null argument");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    std::string err;
    if (!setEnumSymbol(m_camera, name, symbol, &err)) {
        setError(CameraErrorCode::Internal, err);
        return false;
    }
    return true;
}

// 按节点名读 GenICam 字符串特征
bool BaslerCamera::getFeatureString(const char* name, std::string* value)
{
    if (!name || !value) {
        setError(CameraErrorCode::InvalidParameter, "null argument");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    try {
        Pylon::CStringParameter p(nodeMap(m_camera), name);
        *value = p.GetValue().c_str();
        return true;
    } catch (const Pylon::GenericException& e) {
        setError(CameraErrorCode::Internal, pylonErr(name, e));
        return false;
    }
}

// 按节点名写 GenICam 字符串特征
bool BaslerCamera::setFeatureString(const char* name, const char* value)
{
    if (!name || !value) {
        setError(CameraErrorCode::InvalidParameter, "null argument");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    try {
        Pylon::CStringParameter p(nodeMap(m_camera), name);
        p.SetValue(value);
        return true;
    } catch (const Pylon::GenericException& e) {
        setError(CameraErrorCode::Internal, pylonErr(name, e));
        return false;
    }
}

// 触发 GenICam Command 节点一次
bool BaslerCamera::executeCommand(const char* name)
{
    if (!name) {
        setError(CameraErrorCode::InvalidParameter, "name is null");
        return false;
    }
    if (!ensureOpen()) {
        return false;
    }
    try {
        Pylon::CCommandParameter p(nodeMap(m_camera), name);
        p.Execute();
        return true;
    } catch (const Pylon::GenericException& e) {
        setError(CameraErrorCode::Internal, pylonErr(name, e));
        return false;
    }
}

// 读 ExposureTimeAbs（微秒）到 us
bool BaslerCamera::getExposure(double* us)
{
    if (getFeatureFloat("ExposureTime", us)) {
        return true;
    }
    return getFeatureFloat("ExposureTimeAbs", us);
}

// 写 ExposureTimeAbs（微秒）
bool BaslerCamera::setExposure(double us)
{
    if (setFeatureFloat("ExposureTime", us)) {
        return true;
    }
    return setFeatureFloat("ExposureTimeAbs", us);
}

// 读 ExposureTimeAbs 合法区间（微秒）
bool BaslerCamera::getExposureRange(double* minUs, double* maxUs)
{
    if (getFeatureFloatRange("ExposureTime", minUs, maxUs)) {
        return true;
    }
    return getFeatureFloatRange("ExposureTimeAbs", minUs, maxUs);
}

// 读 Gain 当前值
bool BaslerCamera::getGain(double* gain)
{
    if (getFeatureFloat("Gain", gain)) {
        return true;
    }
    return getFeatureFloat("GainRaw", gain);
}

// 写 Gain 节点
bool BaslerCamera::setGain(double gain)
{
    if (setFeatureFloat("Gain", gain)) {
        return true;
    }
    return setFeatureFloat("GainRaw", gain);
}

// 读 Gain 合法取值区间
bool BaslerCamera::getGainRange(double* minGain, double* maxGain)
{
    if (getFeatureFloatRange("Gain", minGain, maxGain)) {
        return true;
    }
    return getFeatureFloatRange("GainRaw", minGain, maxGain);
}

// 读 AcquisitionFrameRate 当前值
bool BaslerCamera::getFrameRate(double* fps)
{
    if (!fps) {
        setError(CameraErrorCode::InvalidParameter, "fps is null");
        return false;
    }
    if (getFeatureFloat("AcquisitionFrameRate", fps)) {
        return true;
    }
    return getFeatureFloat("AcquisitionFrameRateAbs", fps);
}

// 写 AcquisitionFrameRate
bool BaslerCamera::setFrameRate(double fps)
{
    setFeatureBool("AcquisitionFrameRateEnable", true);
    if (setFeatureFloat("AcquisitionFrameRate", fps)) {
        return true;
    }
    return setFeatureFloat("AcquisitionFrameRateAbs", fps);
}

// 读 Width 节点
bool BaslerCamera::getWidth(int64_t* w)
{
    return getFeatureInt("Width", w);
}

// 读 Height 节点
bool BaslerCamera::getHeight(int64_t* h)
{
    return getFeatureInt("Height", h);
}

// 写 Width 节点
bool BaslerCamera::setWidth(int64_t w)
{
    return setFeatureInt("Width", w);
}

// 写 Height 节点
bool BaslerCamera::setHeight(int64_t h)
{
    return setFeatureInt("Height", h);
}

// 读 OffsetX 节点
bool BaslerCamera::getOffsetX(int64_t* x)
{
    return getFeatureInt("OffsetX", x);
}

// 读 OffsetY 节点
bool BaslerCamera::getOffsetY(int64_t* y)
{
    return getFeatureInt("OffsetY", y);
}

// 写 OffsetX 节点
bool BaslerCamera::setOffsetX(int64_t x)
{
    return setFeatureInt("OffsetX", x);
}

// 写 OffsetY 节点
bool BaslerCamera::setOffsetY(int64_t y)
{
    return setFeatureInt("OffsetY", y);
}

// 读 PixelFormat 当前枚举符号
bool BaslerCamera::getPixelFormat(std::string* symbol)
{
    return getFeatureEnum("PixelFormat", symbol);
}

// 写 PixelFormat 枚举符号
bool BaslerCamera::setPixelFormat(const std::string& symbol)
{
    return setFeatureEnum("PixelFormat", symbol.c_str());
}

}
