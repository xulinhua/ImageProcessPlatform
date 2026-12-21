/**
 * @file CameraLibMgr.cpp
 * @brief CameraLibMgr：LoadLibrary 厂商 DLL，经 C 导出枚举/创建，转发全部操作
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "CameraLibMgr.h"
#include "AppPaths.h"
#include "LogMgr.h"
#include "TextEncoding.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <vector>

namespace Vision {

typedef int (*FnCamApiVersion)();
typedef const char* (*FnVendorId)();
typedef const char* (*FnDisplayName)();
typedef void (*FnEnumerate)(std::vector<CameraDeviceInfo>*);
typedef ICamera* (*FnCreateCamera)();

namespace {

std::string paramStr(const ParamMap& p, const char* a, const char* b = 0)
{
    std::string v = p.value(a).toString();
    if (v.empty() && b) {
        v = p.value(b).toString();
    }
    return v;
}

void setErr(std::string* err, const std::string& msg)
{
    if (err) {
        *err = msg;
    }
}

void setErrFromCam(std::string* err, ICamera* cam)
{
    if (err && cam) {
        *err = cam->lastError();
    }
}

void logCamFail(const std::string& action, const std::string& vendor, const std::string& serial, const std::string& detail)
{
    std::string msg = vendor;
    if (!serial.empty()) {
        msg += " sn=";
        msg += serial;
    }
    if (!detail.empty()) {
        msg += " ";
        msg += detail;
    }
    LogMgr::writeSystem(LogLevel::LogLevelError, action, msg);
}

} // namespace

struct VendorEntry {
    HMODULE module;
    std::string vendorId;
    std::string displayName;
    FnEnumerate enumerate;
    FnCreateCamera create;
    VendorEntry()
        : module(0)
        , enumerate(0)
        , create(0)
    {
    }
};

struct CameraLibMgr::Impl {
    bool loaded;
    int loadCount;
    std::vector<VendorEntry> vendors;
    std::map<std::string, ICamera*> opened; ///< key = vendor:serial
    Impl()
        : loaded(false)
        , loadCount(0)
    {
    }
};

// 返回进程内唯一 CameraLibMgr 单例
CameraLibMgr& CameraLibMgr::instance()
{
    static CameraLibMgr mgr;
    return mgr;
}

// 构造管理器，插件尚未加载
CameraLibMgr::CameraLibMgr()
    : m(new Impl)
{
}

// 若未加载则调用 loadAll
int CameraLibMgr::ensureLoaded()
{
    if (m->loaded) {
        return m->loadCount;
    }
    return loadAll();
}

// 扫描并加载 plugins/cameras 下厂商 DLL
int CameraLibMgr::loadAll()
{
    m->loaded = true;
    const std::string dir = AppPaths::pluginsCamerasDir();
    int n = 0;
    std::vector<std::string> warns;
    const std::wstring pat = utf8ToWide(dir + "\\*.dll");
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pat.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) {
        m->loadCount = 0;
        return 0;
    }
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            continue;
        }
        const std::string name = wideToUtf8(fd.cFileName);
        if (name.size() < 11 || name.compare(0, 11, "Plugin.Cam.") != 0) {
            continue;
        }
        const std::wstring full = utf8ToWide(dir + "\\" + name);
        HMODULE mod = LoadLibraryW(full.c_str());
        if (!mod) {
            warns.push_back(name + " LoadLibrary failed");
            continue;
        }
        FnCamApiVersion ver = reinterpret_cast<FnCamApiVersion>(GetProcAddress(mod, "VisionCamPlugin_apiVersion"));
        FnVendorId vid = reinterpret_cast<FnVendorId>(GetProcAddress(mod, "VisionCamPlugin_vendorId"));
        FnDisplayName dname = reinterpret_cast<FnDisplayName>(GetProcAddress(mod, "VisionCamPlugin_displayName"));
        FnEnumerate enu = reinterpret_cast<FnEnumerate>(GetProcAddress(mod, "VisionCamPlugin_enumerate"));
        FnCreateCamera create = reinterpret_cast<FnCreateCamera>(GetProcAddress(mod, "VisionCamPlugin_createCamera"));
        if (!ver || ver() != 1 || !vid || !enu || !create) {
            warns.push_back(name + " api mismatch (need apiVersion/vendorId/enumerate/createCamera)");
            FreeLibrary(mod);
            continue;
        }
        const std::string vendor = vid() ? vid() : "";
        if (vendor.empty()) {
            warns.push_back(name + " empty vendorId");
            FreeLibrary(mod);
            continue;
        }
        bool dup = false;
        for (size_t i = 0; i < m->vendors.size(); ++i) {
            if (m->vendors[i].vendorId == vendor) {
                dup = true;
                break;
            }
        }
        if (dup) {
            warns.push_back(name + " duplicate vendor " + vendor);
            FreeLibrary(mod);
            continue;
        }
        VendorEntry e;
        e.module = mod;
        e.vendorId = vendor;
        e.displayName = (dname && dname()) ? dname() : vendor;
        e.enumerate = enu;
        e.create = create;
        m->vendors.push_back(e);
        ++n;
        // 成功加载的厂商 DLL 保持驻留，不 FreeLibrary
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    for (size_t i = 0; i < warns.size(); ++i) {
        LogMgr::writeSystem(LogLevel::LogLevelWarn, "camera_load", warns[i]);
    }
    if (n > 0) {
        LogMgr::writeSystem(LogLevel::LogLevelInfo, "camera_load",
                            std::to_string(n) + " camera plugins registered");
    }
    m->loadCount = n;
    return n;
}

namespace {

std::string lowerCopy(const std::string& s)
{
    std::string out = s;
    for (size_t i = 0; i < out.size(); ++i) {
        if (out[i] >= 'A' && out[i] <= 'Z') {
            out[i] = static_cast<char>(out[i] - 'A' + 'a');
        }
    }
    return out;
}

// 同一序列号被多厂商插件报出时，优先保留“属主”更可信的条目（不改各厂商插件实现）。
int cameraClaimScore(const CameraDeviceInfo& info)
{
    const std::string vendor = lowerCopy(info.vendorId);
    const std::string vendorName = lowerCopy(info.params.value("vendorName").toString());
    const std::string model = lowerCopy(info.model);
    const std::string title = lowerCopy(info.title);
    int score = 0;
    if (!vendor.empty() && !vendorName.empty() && vendorName.find(vendor) != std::string::npos) {
        score += 100;
    }
    if (vendor == "basler") {
        if (model.find("aca") == 0 || model.find("a2a") == 0 || model.find("a2i") == 0
            || title.find("basler") != std::string::npos || vendorName.find("basler") != std::string::npos) {
            score += 50;
        }
    } else if (vendor == "huaray") {
        if (model.find("mv-") == 0 || vendorName.find("huaray") != std::string::npos
            || vendorName.find("irayple") != std::string::npos || vendorName.find("dahua") != std::string::npos) {
            score += 50;
        }
    } else if (vendor == "hikvision") {
        if (vendorName.find("hik") != std::string::npos || model.find("mv-cs") == 0
            || model.find("mv-ca") == 0 || model.find("mv-ch") == 0) {
            score += 50;
        }
        // 海康 SDK 常枚举到其它品牌 GigE/USB 设备；无属主证据时分数偏低，便于被真正属主覆盖
        score -= 20;
    }
    return score;
}

} // namespace

// 合并各厂商枚举结果
std::vector<CameraDeviceInfo> CameraLibMgr::enumerateAll()
{
    ensureLoaded();
    std::vector<CameraDeviceInfo> all;
    std::map<std::string, size_t> serialIndex;
    for (size_t i = 0; i < m->vendors.size(); ++i) {
        if (!m->vendors[i].enumerate) {
            continue;
        }
        std::vector<CameraDeviceInfo> part;
        m->vendors[i].enumerate(&part);
        for (size_t j = 0; j < part.size(); ++j) {
            CameraDeviceInfo& info = part[j];
            if (info.serial.empty()) {
                all.push_back(info);
                continue;
            }
            std::map<std::string, size_t>::iterator it = serialIndex.find(info.serial);
            if (it == serialIndex.end()) {
                serialIndex[info.serial] = all.size();
                all.push_back(info);
                continue;
            }
            CameraDeviceInfo& existing = all[it->second];
            const int newScore = cameraClaimScore(info);
            const int oldScore = cameraClaimScore(existing);
            if (newScore > oldScore) {
                existing = info;
            }
        }
    }
    return all;
}

// 是否已加载指定厂商插件
bool CameraLibMgr::hasVendor(const std::string& vendorId) const
{
    for (size_t i = 0; i < m->vendors.size(); ++i) {
        if (m->vendors[i].vendorId == vendorId) {
            return true;
        }
    }
    return false;
}

// 已加载厂商键列表
std::vector<std::string> CameraLibMgr::vendors() const
{
    std::vector<std::string> out;
    for (size_t i = 0; i < m->vendors.size(); ++i) {
        out.push_back(m->vendors[i].vendorId);
    }
    return out;
}

// 返回已打开实例指针，未打开为 0
ICamera* CameraLibMgr::camera(const std::string& vendor, const std::string& serial) const
{
    const std::string key = vendor + ":" + serial;
    std::map<std::string, ICamera*>::const_iterator it = m->opened.find(key);
    if (it == m->opened.end()) {
        return 0;
    }
    return it->second;
}

// 要求已打开，否则写错误文本
ICamera* CameraLibMgr::requireOpen(const std::string& vendor, const std::string& serial, std::string* err) const
{
    ICamera* cam = camera(vendor, serial);
    if (!cam || !cam->isOpen()) {
        setErr(err, "相机未打开：" + vendor + ":" + serial);
        return 0;
    }
    return cam;
}

// 按厂商创建并打开，已打开则复用
bool CameraLibMgr::createAndOpen(const ParamMap& params, std::string* err)
{
    ensureLoaded();
    const std::string vendor = paramStr(params, "vendor", "cameraVendor");
    const std::string serial = paramStr(params, "serialNumber", "serial");
    if (vendor.empty()) {
        setErr(err, "缺少相机厂商 vendor");
        logCamFail("camera_open", "", "", "missing vendor");
        return false;
    }
    if (serial.empty()) {
        setErr(err, "缺少相机序列号 serialNumber");
        logCamFail("camera_open", vendor, "", "missing serialNumber");
        return false;
    }
    const std::string cacheKey = vendor + ":" + serial;
    ICamera* existing = camera(vendor, serial);
    if (existing && existing->isOpen()) {
        return true;
    }
    if (existing) {
        existing->close();
        delete existing;
        m->opened.erase(cacheKey);
    }

    FnCreateCamera create = 0;
    for (size_t i = 0; i < m->vendors.size(); ++i) {
        if (m->vendors[i].vendorId == vendor) {
            create = m->vendors[i].create;
            break;
        }
    }
    if (!create) {
        setErr(err, "未加载厂商插件：" + vendor + "（请部署对应 Plugin.Cam.*.dll）");
        logCamFail("camera_open", vendor, serial, "plugin not loaded");
        return false;
    }
    ICamera* cam = create();
    if (!cam) {
        setErr(err, "创建相机实例失败");
        logCamFail("camera_open", vendor, serial, "create returned null");
        return false;
    }
    if (!cam->open(params)) {
        setErrFromCam(err, cam);
        logCamFail("camera_open", vendor, serial, cam->lastError());
        delete cam;
        return false;
    }
    m->opened[cacheKey] = cam;
    return true;
}

// 打开相机（转发 createAndOpen）
bool CameraLibMgr::openCamera(const ParamMap& params, std::string* err)
{
    return createAndOpen(params, err);
}

// 关闭一台缓存相机
bool CameraLibMgr::closeCamera(const std::string& vendor, const std::string& serial)
{
    const std::string key = vendor + ":" + serial;
    std::map<std::string, ICamera*>::iterator it = m->opened.find(key);
    if (it == m->opened.end()) {
        return false;
    }
    if (it->second) {
        it->second->close();
        delete it->second;
    }
    m->opened.erase(it);
    return true;
}

// 关闭全部已打开相机
void CameraLibMgr::closeAll()
{
    for (std::map<std::string, ICamera*>::iterator it = m->opened.begin(); it != m->opened.end(); ++it) {
        if (it->second) {
            it->second->close();
            delete it->second;
        }
    }
    m->opened.clear();
}

// 查询指定相机是否打开
bool CameraLibMgr::isOpen(const std::string& vendor, const std::string& serial) const
{
    ICamera* cam = camera(vendor, serial);
    return cam && cam->isOpen();
}

// 开始取流
bool CameraLibMgr::startGrabbing(const std::string& vendor, const std::string& serial, std::string* err)
{
    ICamera* cam = requireOpen(vendor, serial, err);
    if (!cam) {
        return false;
    }
    if (!cam->startGrabbing()) {
        setErrFromCam(err, cam);
        return false;
    }
    return true;
}

// 停止取流
bool CameraLibMgr::stopGrabbing(const std::string& vendor, const std::string& serial, std::string* err)
{
    ICamera* cam = requireOpen(vendor, serial, err);
    if (!cam) {
        return false;
    }
    if (!cam->stopGrabbing()) {
        setErrFromCam(err, cam);
        return false;
    }
    return true;
}

// 查询是否正在取流
bool CameraLibMgr::isGrabbing(const std::string& vendor, const std::string& serial) const
{
    ICamera* cam = camera(vendor, serial);
    return cam && cam->isGrabbing();
}

// 转发到已打开实例的 setTriggerMode
bool CameraLibMgr::setTriggerMode(const std::string& vendor, const std::string& serial, CameraTriggerMode mode, std::string* err)
{
    ICamera* cam = requireOpen(vendor, serial, err);
    if (!cam) {
        return false;
    }
    if (!cam->setTriggerMode(mode)) {
        setErrFromCam(err, cam);
        return false;
    }
    return true;
}

// 转发到已打开实例的 getTriggerMode
bool CameraLibMgr::getTriggerMode(const std::string& vendor, const std::string& serial, CameraTriggerMode* mode, std::string* err)
{
    ICamera* cam = requireOpen(vendor, serial, err);
    if (!cam) {
        return false;
    }
    if (!cam->getTriggerMode(mode)) {
        setErrFromCam(err, cam);
        return false;
    }
    return true;
}

// 转发到已打开实例的 setTriggerSource
bool CameraLibMgr::setTriggerSource(const std::string& vendor, const std::string& serial, const std::string& source, std::string* err)
{
    ICamera* cam = requireOpen(vendor, serial, err);
    if (!cam) {
        return false;
    }
    if (!cam->setTriggerSource(source)) {
        setErrFromCam(err, cam);
        return false;
    }
    return true;
}

// 转发到已打开实例的 getTriggerSource
bool CameraLibMgr::getTriggerSource(const std::string& vendor, const std::string& serial, std::string* source, std::string* err)
{
    ICamera* cam = requireOpen(vendor, serial, err);
    if (!cam) {
        return false;
    }
    if (!cam->getTriggerSource(source)) {
        setErrFromCam(err, cam);
        return false;
    }
    return true;
}

// 软触发一次
bool CameraLibMgr::executeSoftwareTrigger(const std::string& vendor, const std::string& serial, std::string* err)
{
    ICamera* cam = requireOpen(vendor, serial, err);
    if (!cam) {
        return false;
    }
    if (!cam->executeSoftwareTrigger()) {
        setErrFromCam(err, cam);
        return false;
    }
    return true;
}

// 同步取一帧
HsCommData::HsImage CameraLibMgr::grab(const ParamMap& params, int64_t frameId, int timeoutMs, std::string* err)
{
    ensureLoaded();
    const std::string vendor = paramStr(params, "vendor", "cameraVendor");
    const std::string serial = paramStr(params, "serialNumber", "serial");
    if (vendor.empty() || serial.empty()) {
        setErr(err, "缺少 vendor 或 serialNumber");
        return HsCommData::HsImage();
    }
    if (!isOpen(vendor, serial)) {
        if (!createAndOpen(params, err)) {
            return HsCommData::HsImage();
        }
    }
    ICamera* cam = requireOpen(vendor, serial, err);
    if (!cam) {
        return HsCommData::HsImage();
    }
    if (!cam->isGrabbing()) {
        // 兼容：未显式 start 时按连续模式启动
        CameraTriggerMode mode = CameraTriggerMode::Continuous;
        cam->getTriggerMode(&mode);
        if (!cam->startGrabbing()) {
            setErrFromCam(err, cam);
            return HsCommData::HsImage();
        }
    }
    return cam->grab(frameId, timeoutMs, err);
}

// 注册帧回调
bool CameraLibMgr::setFrameCallback(const std::string& vendor, const std::string& serial, CameraFrameCallback cb, void* user, std::string* err)
{
    ICamera* cam = requireOpen(vendor, serial, err);
    if (!cam) {
        return false;
    }
    if (!cam->setFrameCallback(cb, user)) {
        setErrFromCam(err, cam);
        return false;
    }
    return true;
}

// 清除帧回调
bool CameraLibMgr::clearFrameCallback(const std::string& vendor, const std::string& serial, std::string* err)
{
    ICamera* cam = requireOpen(vendor, serial, err);
    if (!cam) {
        return false;
    }
    if (!cam->clearFrameCallback()) {
        setErrFromCam(err, cam);
        return false;
    }
    return true;
}

// 注册事件回调
bool CameraLibMgr::setEventCallback(const std::string& vendor, const std::string& serial, CameraEventCallback cb, void* user, std::string* err)
{
    ICamera* cam = requireOpen(vendor, serial, err);
    if (!cam) {
        return false;
    }
    if (!cam->setEventCallback(cb, user)) {
        setErrFromCam(err, cam);
        return false;
    }
    return true;
}

// 转发到已打开实例的 setBufferCount
bool CameraLibMgr::setBufferCount(const std::string& vendor, const std::string& serial, unsigned int count, std::string* err)
{
    ICamera* cam = requireOpen(vendor, serial, err);
    if (!cam) {
        return false;
    }
    if (!cam->setBufferCount(count)) {
        setErrFromCam(err, cam);
        return false;
    }
    return true;
}

#define VISION_MGR_FWD1(retCall) \
    ICamera* cam = requireOpen(vendor, serial, err); \
    if (!cam) { return false; } \
    if (!(retCall)) { setErrFromCam(err, cam); return false; } \
    return true;

// 转发到已打开实例的 getExposure
bool CameraLibMgr::getExposure(const std::string& vendor, const std::string& serial, double* us, std::string* err)
{
    VISION_MGR_FWD1(cam->getExposure(us));
}
// 转发到已打开实例的 setExposure
bool CameraLibMgr::setExposure(const std::string& vendor, const std::string& serial, double us, std::string* err)
{
    VISION_MGR_FWD1(cam->setExposure(us));
}
// 转发到已打开实例的 getExposureRange
bool CameraLibMgr::getExposureRange(const std::string& vendor, const std::string& serial, double* minUs, double* maxUs, std::string* err)
{
    VISION_MGR_FWD1(cam->getExposureRange(minUs, maxUs));
}
// 转发到已打开实例的 getGain
bool CameraLibMgr::getGain(const std::string& vendor, const std::string& serial, double* gain, std::string* err)
{
    VISION_MGR_FWD1(cam->getGain(gain));
}
// 转发到已打开实例的 setGain
bool CameraLibMgr::setGain(const std::string& vendor, const std::string& serial, double gain, std::string* err)
{
    VISION_MGR_FWD1(cam->setGain(gain));
}
// 转发到已打开实例的 getGainRange
bool CameraLibMgr::getGainRange(const std::string& vendor, const std::string& serial, double* minG, double* maxG, std::string* err)
{
    VISION_MGR_FWD1(cam->getGainRange(minG, maxG));
}
// 转发到已打开实例的 getFeatureInt
bool CameraLibMgr::getFeatureInt(const std::string& vendor, const std::string& serial, const char* name, int64_t* value, std::string* err)
{
    VISION_MGR_FWD1(cam->getFeatureInt(name, value));
}
// 转发到已打开实例的 setFeatureInt
bool CameraLibMgr::setFeatureInt(const std::string& vendor, const std::string& serial, const char* name, int64_t value, std::string* err)
{
    VISION_MGR_FWD1(cam->setFeatureInt(name, value));
}
// 转发到已打开实例的 getFeatureFloat
bool CameraLibMgr::getFeatureFloat(const std::string& vendor, const std::string& serial, const char* name, double* value, std::string* err)
{
    VISION_MGR_FWD1(cam->getFeatureFloat(name, value));
}
// 转发到已打开实例的 setFeatureFloat
bool CameraLibMgr::setFeatureFloat(const std::string& vendor, const std::string& serial, const char* name, double value, std::string* err)
{
    VISION_MGR_FWD1(cam->setFeatureFloat(name, value));
}
// 转发到已打开实例的 getFeatureBool
bool CameraLibMgr::getFeatureBool(const std::string& vendor, const std::string& serial, const char* name, bool* value, std::string* err)
{
    VISION_MGR_FWD1(cam->getFeatureBool(name, value));
}
// 转发到已打开实例的 setFeatureBool
bool CameraLibMgr::setFeatureBool(const std::string& vendor, const std::string& serial, const char* name, bool value, std::string* err)
{
    VISION_MGR_FWD1(cam->setFeatureBool(name, value));
}
// 转发到已打开实例的 getFeatureEnum
bool CameraLibMgr::getFeatureEnum(const std::string& vendor, const std::string& serial, const char* name, std::string* symbol, std::string* err)
{
    VISION_MGR_FWD1(cam->getFeatureEnum(name, symbol));
}
// 转发到已打开实例的 setFeatureEnum
bool CameraLibMgr::setFeatureEnum(const std::string& vendor, const std::string& serial, const char* name, const char* symbol, std::string* err)
{
    VISION_MGR_FWD1(cam->setFeatureEnum(name, symbol));
}
// 转发到已打开实例的 getFeatureString
bool CameraLibMgr::getFeatureString(const std::string& vendor, const std::string& serial, const char* name, std::string* value, std::string* err)
{
    VISION_MGR_FWD1(cam->getFeatureString(name, value));
}
// 转发到已打开实例的 setFeatureString
bool CameraLibMgr::setFeatureString(const std::string& vendor, const std::string& serial, const char* name, const char* value, std::string* err)
{
    VISION_MGR_FWD1(cam->setFeatureString(name, value));
}
// 转发到已打开实例的 executeCommand
bool CameraLibMgr::executeCommand(const std::string& vendor, const std::string& serial, const char* name, std::string* err)
{
    VISION_MGR_FWD1(cam->executeCommand(name));
}


// 转发到已打开实例的 getFrameRate
bool CameraLibMgr::getFrameRate(const std::string& vendor, const std::string& serial, double* fps, std::string* err)
{
    VISION_MGR_FWD1(cam->getFrameRate(fps));
}
// 转发到已打开实例的 setFrameRate
bool CameraLibMgr::setFrameRate(const std::string& vendor, const std::string& serial, double fps, std::string* err)
{
    VISION_MGR_FWD1(cam->setFrameRate(fps));
}
// 转发到已打开实例的 getWidth
bool CameraLibMgr::getWidth(const std::string& vendor, const std::string& serial, int64_t* w, std::string* err)
{
    VISION_MGR_FWD1(cam->getWidth(w));
}
// 转发到已打开实例的 getHeight
bool CameraLibMgr::getHeight(const std::string& vendor, const std::string& serial, int64_t* h, std::string* err)
{
    VISION_MGR_FWD1(cam->getHeight(h));
}
// 转发到已打开实例的 setWidth
bool CameraLibMgr::setWidth(const std::string& vendor, const std::string& serial, int64_t w, std::string* err)
{
    VISION_MGR_FWD1(cam->setWidth(w));
}
// 转发到已打开实例的 setHeight
bool CameraLibMgr::setHeight(const std::string& vendor, const std::string& serial, int64_t h, std::string* err)
{
    VISION_MGR_FWD1(cam->setHeight(h));
}
// 转发到已打开实例的 getOffsetX
bool CameraLibMgr::getOffsetX(const std::string& vendor, const std::string& serial, int64_t* x, std::string* err)
{
    VISION_MGR_FWD1(cam->getOffsetX(x));
}
// 转发到已打开实例的 getOffsetY
bool CameraLibMgr::getOffsetY(const std::string& vendor, const std::string& serial, int64_t* y, std::string* err)
{
    VISION_MGR_FWD1(cam->getOffsetY(y));
}
// 转发到已打开实例的 setOffsetX
bool CameraLibMgr::setOffsetX(const std::string& vendor, const std::string& serial, int64_t x, std::string* err)
{
    VISION_MGR_FWD1(cam->setOffsetX(x));
}
// 转发到已打开实例的 setOffsetY
bool CameraLibMgr::setOffsetY(const std::string& vendor, const std::string& serial, int64_t y, std::string* err)
{
    VISION_MGR_FWD1(cam->setOffsetY(y));
}
// 转发到已打开实例的 getPixelFormat
bool CameraLibMgr::getPixelFormat(const std::string& vendor, const std::string& serial, std::string* symbol, std::string* err)
{
    VISION_MGR_FWD1(cam->getPixelFormat(symbol));
}
// 转发到已打开实例的 setPixelFormat
bool CameraLibMgr::setPixelFormat(const std::string& vendor, const std::string& serial, const std::string& symbol, std::string* err)
{
    VISION_MGR_FWD1(cam->setPixelFormat(symbol));
}

#undef VISION_MGR_FWD1

// 加载全部相机厂商插件
int loadCameraPlugins()
{
    return CameraLibMgr::instance().loadAll();
}

}
