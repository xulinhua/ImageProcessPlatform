/**
 * @file DeviceControl.cpp
 * @brief 相机/控制卡/PLC 设备控制：枚举、打开与相机 grabOne
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "DeviceControl.h"
#include "CameraLibMgr.h"
#include "LogMgr.h"
#include "AppPaths.h"
#include "Translate.h"
#include <cstdio>
#include <cstring>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace Vision {

namespace {

bool dirExists(const std::string& path)
{
    if (path.empty()) {
        return false;
    }
#ifdef _WIN32
    const DWORD attr = GetFileAttributesA(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
#else
    return false;
#endif
}

} // namespace

// 构造未打开的相机控制
CamDeviceControl::CamDeviceControl()
    : m_open(false)
{
}

// 枚举文件夹/盘符文件源
std::vector<DeviceProbeInfo> CamDeviceControl::enumerateFileSources()
{
    std::vector<DeviceProbeInfo> list;
    DeviceProbeInfo samples;
    samples.key = AppPaths::exeDir() + "/samples";
    samples.title = std::string(Translate::tr("示例图 samples"));
    samples.params.insert("folder", samples.key);
    list.push_back(samples);
#ifdef _WIN32
    char drives[256] = { 0 };
    if (GetLogicalDriveStringsA(sizeof(drives) - 1, drives) > 0) {
        for (char* p = drives; *p; p += strlen(p) + 1) {
            DeviceProbeInfo info;
            info.key = p;
            std::string title = p;
            if (!title.empty() && (title[title.size() - 1] == '\\' || title[title.size() - 1] == '/')) {
                title.resize(title.size() - 1);
            }
            info.title = std::string(Translate::tr("磁盘 ")) + title;
            info.params.insert("folder", info.key);
            list.push_back(info);
        }
    }
#endif
    return list;
}

// 经 CameraLibMgr 枚举真相机
std::vector<DeviceProbeInfo> CamDeviceControl::enumerateSdkCameras()
{
    std::vector<DeviceProbeInfo> list;
    CameraLibMgr::instance().ensureLoaded();
    const std::vector<CameraDeviceInfo> cams = CameraLibMgr::instance().enumerateAll();
    for (size_t i = 0; i < cams.size(); ++i) {
        DeviceProbeInfo p;
        p.key = cams[i].key;
        p.title = cams[i].title;
        p.params = cams[i].params;
        list.push_back(p);
    }
    return list;
}

// 枚举文件源与 SDK 相机
std::vector<DeviceProbeInfo> CamDeviceControl::enumerate()
{
    std::vector<DeviceProbeInfo> list = enumerateFileSources();
    const std::vector<DeviceProbeInfo> cams = enumerateSdkCameras();
    list.insert(list.end(), cams.begin(), cams.end());
    return list;
}

// 打开文件源或 SDK 相机
bool CamDeviceControl::open(const HardwareDevice& device)
{
    m_open = false;
    m_folder.clear();
    m_vendor.clear();
    m_serial.clear();
    m_error.clear();
    if (device.kind != DeviceKind::DeviceCamera && device.kind != DeviceKind::DeviceFolder) {
        m_error = std::string(Translate::tr("不是相机或文件夹设备"));
        return false;
    }
    if (device.kind == DeviceKind::DeviceFolder
        || device.cameraBackend == CameraBackend::CameraBackendFile) {
        std::string folder = device.defaultParams.value("folder").toString();
        if (folder.empty()) {
            folder = device.defaultParams.value("file").toString();
        }
        if (folder.empty()) {
            m_error = std::string(Translate::tr("文件源未配置路径"));
            return false;
        }
        if (!dirExists(folder)) {
            m_error = std::string(Translate::tr("目录不存在：")) + folder;
            return false;
        }
        m_folder = folder;
        m_open = true;
        return true;
    }
    if (device.cameraBackend == CameraBackend::CameraBackendSdk) {
        std::string vendor = device.defaultParams.value("vendor").toString();
        if (vendor.empty()) {
            vendor = device.defaultParams.value("cameraVendor").toString();
        }
        std::string serial = device.defaultParams.value("serialNumber").toString();
        if (serial.empty()) {
            serial = device.defaultParams.value("serial").toString();
        }
        if (vendor.empty()) {
            m_error = std::string(Translate::tr("真相机未配置厂商 vendor"));
            return false;
        }
        if (serial.empty()) {
            m_error = std::string(Translate::tr("真相机未配置序列号 serialNumber"));
            return false;
        }
        CameraLibMgr::instance().ensureLoaded();
        if (!CameraLibMgr::instance().hasVendor(vendor)) {
            m_error = std::string(Translate::tr("未加载对应相机插件：")) + vendor;
            return false;
        }
        ParamMap params = device.defaultParams;
        params.insert("vendor", vendor);
        params.insert("serialNumber", serial);
        std::string err;
        if (!CameraLibMgr::instance().openCamera(params, &err)) {
            m_error = err.empty() ? std::string(Translate::tr("打开相机失败")) : err;
            LogMgr::writeSystem(LogLevel::LogLevelError, "device_open",
                std::string("camera ") + vendor + " sn=" + serial + " " + m_error);
            return false;
        }
        m_vendor = vendor;
        m_serial = serial;
        m_open = true;
        return true;
    }
    m_error = std::string(Translate::tr("未知相机后端"));
    return false;
}

// 关闭当前文件源或 SDK 相机
void CamDeviceControl::close()
{
    if (!m_vendor.empty() && !m_serial.empty()) {
        CameraLibMgr::instance().closeCamera(m_vendor, m_serial);
    }
    m_open = false;
    m_folder.clear();
    m_vendor.clear();
    m_serial.clear();
}

// 是否已打开
bool CamDeviceControl::isOpen() const
{
    return m_open;
}

// 最近一次失败原因
std::string CamDeviceControl::lastError() const
{
    return m_error;
}

// 采一帧用于连接测试；黑图也算成功
bool CamDeviceControl::grabOne(const HardwareDevice& device, HsCommData::HsImage* outImage, std::string* err)
{
    if (!outImage) {
        if (err) {
            *err = "outImage is null";
        }
        return false;
    }
    *outImage = HsCommData::HsImage();
    if (!open(device)) {
        if (err) {
            *err = m_error;
        }
        return false;
    }
    if (device.kind == DeviceKind::DeviceFolder
        || device.cameraBackend == CameraBackend::CameraBackendFile) {
        // 文件源连接测试只校验目录，不在此读图（读图由采集工具完成）
        if (err) {
            *err = std::string(Translate::tr("文件源目录可用：")) + m_folder;
        }
        return true;
    }

    CameraLibMgr& mgr = CameraLibMgr::instance();
    std::string e;
    ParamMap params = device.defaultParams;
    params.insert("vendor", m_vendor);
    params.insert("serialNumber", m_serial);

    const double exposureUs = params.value("exposureUs").toDouble(0.0);
    if (exposureUs > 0.0) {
        if (!mgr.setExposure(m_vendor, m_serial, exposureUs, &e)) {
            m_error = e.empty() ? std::string(Translate::tr("设置曝光失败")) : e;
            if (err) { *err = m_error; }
            return false;
        }
    }
    // gain 为 0 表示未设置（参数缺省值），不覆盖相机当前增益
    if (!params.value("gain").isNull() && params.value("gain").toDouble(0.0) != 0.0) {
        double gmin = 0.0;
        double gmax = 0.0;
        const bool hasGainRange = mgr.getGainRange(m_vendor, m_serial, &gmin, &gmax, &e) && gmax > gmin;
        if (hasGainRange) {
            if (!mgr.setGain(m_vendor, m_serial, params.value("gain").toDouble(0.0), &e)) {
                m_error = e.empty() ? std::string(Translate::tr("设置增益失败")) : e;
                if (err) { *err = m_error; }
                return false;
            }
        }
    }

    std::string modeSym = params.value("triggerMode").toString();
    if (modeSym.empty()) {
        modeSym = "Continuous";
    }
    CameraTriggerMode mode = CameraTriggerMode::Continuous;
    if (modeSym == "Software") {
        mode = CameraTriggerMode::Software;
    } else if (modeSym == "Hardware") {
        mode = CameraTriggerMode::Hardware;
    }
    const std::string src = params.value("triggerSource").toString();
    if (!src.empty() && mode == CameraTriggerMode::Hardware) {
        mgr.setTriggerSource(m_vendor, m_serial, src, &e);
    }
    if (!mgr.setTriggerMode(m_vendor, m_serial, mode, &e)) {
        m_error = e.empty() ? std::string(Translate::tr("设置触发模式失败")) : e;
        if (err) { *err = m_error; }
        return false;
    }
    if (!mgr.startGrabbing(m_vendor, m_serial, &e)) {
        m_error = e.empty() ? std::string(Translate::tr("开始取流失败")) : e;
        if (err) { *err = m_error; }
        return false;
    }
    if (mode == CameraTriggerMode::Software) {
        mgr.executeSoftwareTrigger(m_vendor, m_serial, &e);
    }
    HsCommData::HsImage img = mgr.grab(params, 1, 5000, &e);
    mgr.stopGrabbing(m_vendor, m_serial, 0);
    if (img.isNull()) {
        m_error = e.empty() ? std::string(Translate::tr("采图失败")) : e;
        if (err) {
            *err = m_error;
        }
        return false;
    }
    *outImage = img;
    m_error.clear();
    return true;
}

// 构造未打开的控制卡控制
ControlCardDeviceControl::ControlCardDeviceControl()
    : m_open(false)
{
}

// 返回控制卡占位项
std::vector<DeviceProbeInfo> ControlCardDeviceControl::enumerate()
{
    std::vector<DeviceProbeInfo> list;
    DeviceProbeInfo tip;
    tip.key = "stub.controlcard";
    tip.title = std::string(Translate::tr("(no control card found yet; can register manually)"));
    tip.params.insert("vendor", std::string(""));
    tip.params.insert("address", std::string(""));
    list.push_back(tip);
    return list;
}

// 校验种类后标记打开（驱动未接入）
bool ControlCardDeviceControl::open(const HardwareDevice& device)
{
    m_open = false;
    m_error.clear();
    if (device.kind != DeviceKind::DeviceControlCard) {
        m_error = std::string(Translate::tr("not a control-card device"));
        return false;
    }
    m_open = true;
    return true;
}

// 关闭控制卡
void ControlCardDeviceControl::close()
{
    m_open = false;
}

// 是否已打开
bool ControlCardDeviceControl::isOpen() const
{
    return m_open;
}

// 最近一次失败原因
std::string ControlCardDeviceControl::lastError() const
{
    return m_error;
}

// 构造未打开的 PLC 控制
PlcDeviceControl::PlcDeviceControl()
    : m_open(false)
{
}

// 返回 PLC 占位项
std::vector<DeviceProbeInfo> PlcDeviceControl::enumerate()
{
    std::vector<DeviceProbeInfo> list;
    DeviceProbeInfo tip;
    tip.key = "stub.plc";
    tip.title = std::string(Translate::tr("(configure a MODBUS channel in Comm Manager, then register PLC)"));
    tip.params.insert("commChannelId", std::string(""));
    tip.params.insert("slaveId", 1);
    list.push_back(tip);
    return list;
}

// 校验种类并要求已绑定通信通道
bool PlcDeviceControl::open(const HardwareDevice& device)
{
    m_open = false;
    m_error.clear();
    if (device.kind != DeviceKind::DevicePlc) {
        m_error = std::string(Translate::tr("not a PLC device"));
        return false;
    }
    if (channelIdOf(device).empty()) {
        m_error = std::string(Translate::tr("未绑定通信通道"));
        return false;
    }
    m_open = true;
    return true;
}

// 关闭 PLC
void PlcDeviceControl::close()
{
    m_open = false;
}

// 是否已打开
bool PlcDeviceControl::isOpen() const
{
    return m_open;
}

// 最近一次失败原因
std::string PlcDeviceControl::lastError() const
{
    return m_error;
}

// 读取绑定的通信通道 id
std::string PlcDeviceControl::channelIdOf(const HardwareDevice& device)
{
    return device.defaultParams.value("commChannelId").toString();
}

}
