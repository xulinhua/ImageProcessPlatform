/**
 * @file HardwareRuntime.cpp
 * @brief 硬件运行时实现
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "HardwareRuntime.h"
#include "CameraLibMgr.h"
#include "CommMgr.h"
#include "HardwareConfigStore.h"
#include "Solution.h"
#include "Translate.h"
#include "LogMgr.h"
#include <sstream>

namespace Vision {

namespace {

std::string stateKey(const ObjectId& id)
{
    return id.toString();
}

bool overrideMapsEqual(const ParamMap& a, const ParamMap& b)
{
    const char* keys[] = { "exposureUs", "gain", "triggerMode", "triggerSource" };
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i) {
        const bool ac = a.contains(keys[i]) && !a.value(keys[i]).isNull();
        const bool bc = b.contains(keys[i]) && !b.value(keys[i]).isNull();
        if (ac != bc) {
            return false;
        }
        if (!ac) {
            continue;
        }
        if (std::string(keys[i]) == "triggerMode" || std::string(keys[i]) == "triggerSource") {
            if (a.value(keys[i]).toString() != b.value(keys[i]).toString()) {
                return false;
            }
        } else if (a.value(keys[i]).toDouble(0.0) != b.value(keys[i]).toDouble(0.0)) {
            return false;
        }
    }
    return true;
}

bool hasCameraOverride(const ParamMap& overrides)
{
    if (overrides.contains("exposureUs") && !overrides.value("exposureUs").isNull()) {
        return true;
    }
    if (overrides.contains("gain") && !overrides.value("gain").isNull()) {
        return true;
    }
    if (!overrides.value("triggerMode").toString().empty()) {
        return true;
    }
    return false;
}

CameraTriggerMode toCamTrigger(CameraTriggerSetting s)
{
    switch (s) {
    case CameraTriggerSetting::TriggerSoftware: return CameraTriggerMode::Software;
    case CameraTriggerSetting::TriggerHardware: return CameraTriggerMode::Hardware;
    default: return CameraTriggerMode::Continuous;
    }
}

} // namespace

HardwareRuntime& HardwareRuntime::instance()
{
    static HardwareRuntime s;
    return s;
}

HardwareRuntime::HardwareRuntime()
    : m_sol(0)
{
}

HardwareRuntime::~HardwareRuntime()
{
}

void HardwareRuntime::bindSolution(Solution* solution)
{
    m_sol = solution;
}

Solution* HardwareRuntime::solution() const
{
    return m_sol;
}

void HardwareRuntime::notify(const ObjectId& id, DeviceState state)
{
    for (size_t i = 0; i < m_listeners.size(); ++i) {
        if (m_listeners[i]) {
            m_listeners[i]->onDeviceStateChanged(id, state);
        }
    }
}

void HardwareRuntime::setState(const ObjectId& id, DeviceState state, const std::string& errText)
{
    DeviceRuntimeState& st = m_states[stateKey(id)];
    st.deviceId = id;
    st.state = state;
    if (!errText.empty()) {
        st.lastErrorText = errText;
    }
    if (state == DeviceState::StateDisconnected || state == DeviceState::StateLost || state == DeviceState::StateFault) {
        // keep counters
    }
    notify(id, state);
    std::ostringstream oss;
    oss << "HardwareRuntime state " << id.toString() << " -> " << deviceStateTitle(state);
    if (!errText.empty()) {
        oss << " err=" << errText;
    }
    LogMgr::writeSystem(LogLevel::LogLevelInfo, "hardware_state", oss.str());
}

bool HardwareRuntime::vendorSerialOf(const HardwareDevice& d, std::string* vendor, std::string* serial, std::string* err) const
{
    if (!vendor || !serial) {
        return false;
    }
    *vendor = d.identity.vendor;
    *serial = d.identity.serialNumber;
    if (vendor->empty()) {
        *vendor = d.defaultParams.value("vendor").toString();
    }
    if (vendor->empty()) {
        *vendor = d.defaultParams.value("cameraVendor").toString();
    }
    if (serial->empty()) {
        *serial = d.defaultParams.value("serialNumber").toString();
    }
    if (serial->empty()) {
        *serial = d.defaultParams.value("serial").toString();
    }
    if (vendor->empty() || serial->empty()) {
        if (err) {
            *err = Translate::tr("相机缺少厂商或序列号");
        }
        return false;
    }
    return true;
}

std::vector<DiscoveredDevice> HardwareRuntime::discover(DeviceKind kind)
{
    std::vector<DiscoveredDevice> out;
    if (kind == DeviceKind::DeviceCamera) {
        CameraLibMgr::instance().ensureLoaded();
        const std::vector<CameraDeviceInfo> cams = CameraLibMgr::instance().enumerateAll();
        for (size_t i = 0; i < cams.size(); ++i) {
            DiscoveredDevice d;
            d.key = cams[i].key;
            d.title = cams[i].title;
            d.params = cams[i].params;
            d.vendor = cams[i].params.value("vendor").toString();
            if (d.vendor.empty()) {
                d.vendor = cams[i].params.value("cameraVendor").toString();
            }
            d.model = cams[i].params.value("model").toString();
            d.serialNumber = cams[i].params.value("serialNumber").toString();
            if (d.serialNumber.empty()) {
                d.serialNumber = cams[i].params.value("serial").toString();
            }
            d.driverId = d.vendor.empty() ? std::string() : (std::string("cam.") + d.vendor);
            if (m_sol) {
                for (size_t j = 0; j < m_sol->inventory.size(); ++j) {
                    const HardwareDevice& h = m_sol->inventory[j];
                    if (h.kind != DeviceKind::DeviceCamera) {
                        continue;
                    }
                    if (h.identity.vendor == d.vendor && h.identity.serialNumber == d.serialNumber
                        && !d.serialNumber.empty()) {
                        d.alreadyRegisteredId = h.id;
                        break;
                    }
                }
            }
            out.push_back(d);
        }
        return out;
    }
    if (kind == DeviceKind::DevicePlc) {
        if (!m_sol) {
            return out;
        }
        for (size_t i = 0; i < m_sol->commChannels.size(); ++i) {
            const CommChannel& ch = m_sol->commChannels[i];
            DiscoveredDevice d;
            d.key = ch.id.toString();
            d.title = ch.name;
            d.params.insert("commChannelId", ch.id.toString());
            d.params.insert("slaveId", 1);
            d.driverId = "plc.modbus";
            out.push_back(d);
        }
        return out;
    }
    // Light / IoMotion: no driver yet
    return out;
}

std::vector<DiscoveredDevice> HardwareRuntime::discoverImageSources()
{
    std::vector<DiscoveredDevice> out;
    DiscoveredDevice folder;
    folder.key = "folder";
    folder.title = Translate::tr("文件夹");
    folder.driverId = "sim.folder";
    out.push_back(folder);
    DiscoveredDevice files;
    files.key = "fileList";
    files.title = Translate::tr("图像列表");
    files.driverId = "sim.fileList";
    out.push_back(files);
    return out;
}

bool HardwareRuntime::connect(const ObjectId& id, std::string* err)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    if (!m_sol) {
        if (err) {
            *err = Translate::tr("未绑定方案");
        }
        return false;
    }
    HardwareDevice* d = m_sol->findDevice(id);
    if (!d) {
        if (err) {
            *err = Translate::tr("设备不存在");
        }
        return false;
    }
    setState(id, DeviceState::StateConnecting);
    if (d->kind == DeviceKind::DeviceCamera) {
        std::string vendor;
        std::string serial;
        if (!vendorSerialOf(*d, &vendor, &serial, err)) {
            setState(id, DeviceState::StateFault, err ? *err : std::string());
            return false;
        }
        ParamMap params = d->defaultParams;
        params.insert("vendor", vendor);
        params.insert("serialNumber", serial);
        std::string localErr;
        if (!CameraLibMgr::instance().openCamera(params, &localErr)) {
            if (err) {
                *err = localErr;
            }
            setState(id, DeviceState::StateFault, localErr);
            return false;
        }
        applySettings(id, 0);
        setState(id, DeviceState::StateConnected);
        DeviceRuntimeState& st = m_states[stateKey(id)];
        st.present = true;
        return true;
    }
    if (d->kind == DeviceKind::DevicePlc) {
        if (d->plcSettings.commChannelId.empty()) {
            d->syncSettingsFromParams();
        }
        if (d->plcSettings.commChannelId.empty()) {
            const std::string msg = Translate::tr("未绑定通信通道");
            if (err) {
                *err = msg;
            }
            setState(id, DeviceState::StateFault, msg);
            return false;
        }
        const ObjectId channelId(d->plcSettings.commChannelId);
        const CommChannel* ch = m_sol->findCommChannel(channelId);
        if (!ch) {
            const std::string msg = Translate::tr("通信通道不存在");
            if (err) {
                *err = msg;
            }
            setState(id, DeviceState::StateFault, msg);
            return false;
        }
        std::string localErr;
        if (!CommMgr::instance().openChannel(*ch, &localErr)) {
            if (err) {
                *err = localErr.empty() ? Translate::tr("打开通信通道失败") : localErr;
            }
            setState(id, DeviceState::StateFault, localErr);
            return false;
        }
        setState(id, DeviceState::StateConnected);
        DeviceRuntimeState& st = m_states[stateKey(id)];
        st.present = true;
        return true;
    }
    if (d->kind == DeviceKind::DeviceLight || d->kind == DeviceKind::DeviceControlCard) {
        const std::string msg = Translate::tr("暂无可用驱动");
        if (err) {
            *err = msg;
        }
        setState(id, DeviceState::StateFault, msg);
        return false;
    }
    const std::string msg = Translate::tr("不支持的设备种类");
    if (err) {
        *err = msg;
    }
    setState(id, DeviceState::StateFault, msg);
    return false;
}

void HardwareRuntime::disconnect(const ObjectId& id)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    if (!m_sol) {
        return;
    }
    HardwareDevice* d = m_sol->findDevice(id);
    if (!d) {
        return;
    }
    if (d->kind == DeviceKind::DeviceCamera) {
        std::string vendor;
        std::string serial;
        if (vendorSerialOf(*d, &vendor, &serial, 0)) {
            if (CameraLibMgr::instance().isGrabbing(vendor, serial)) {
                CameraLibMgr::instance().stopGrabbing(vendor, serial, 0);
            }
            CameraLibMgr::instance().closeCamera(vendor, serial);
        }
        m_appliedOverrides.erase(stateKey(id));
    } else if (d->kind == DeviceKind::DevicePlc) {
        if (d->plcSettings.commChannelId.empty()) {
            d->syncSettingsFromParams();
        }
        const std::string channelStr = d->plcSettings.commChannelId;
        if (!channelStr.empty()) {
            bool shared = false;
            for (size_t i = 0; i < m_sol->inventory.size(); ++i) {
                HardwareDevice& other = m_sol->inventory[i];
                if (other.id == id || other.kind != DeviceKind::DevicePlc) {
                    continue;
                }
                if (other.plcSettings.commChannelId.empty()) {
                    other.syncSettingsFromParams();
                }
                if (other.plcSettings.commChannelId != channelStr) {
                    continue;
                }
                const std::map<std::string, DeviceRuntimeState>::const_iterator it =
                    m_states.find(stateKey(other.id));
                if (it != m_states.end()
                    && (it->second.state == DeviceState::StateConnected
                        || it->second.state == DeviceState::StateConnecting)) {
                    shared = true;
                    break;
                }
            }
            if (!shared) {
                CommMgr::instance().closeChannel(ObjectId(channelStr));
            }
        }
    }
    setState(id, DeviceState::StateDisconnected);
}

bool HardwareRuntime::startGrabbing(const ObjectId& id, std::string* err)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    if (!m_sol) {
        if (err) {
            *err = Translate::tr("未绑定方案");
        }
        return false;
    }
    HardwareDevice* d = m_sol->findDevice(id);
    if (!d || d->kind != DeviceKind::DeviceCamera) {
        if (err) {
            *err = Translate::tr("不是相机");
        }
        return false;
    }
    std::string vendor;
    std::string serial;
    if (!vendorSerialOf(*d, &vendor, &serial, err)) {
        return false;
    }
    if (!CameraLibMgr::instance().isOpen(vendor, serial)) {
        if (!connect(id, err)) {
            return false;
        }
    }
    std::string localErr;
    if (!CameraLibMgr::instance().startGrabbing(vendor, serial, &localErr)) {
        if (err) {
            *err = localErr;
        }
        setState(id, DeviceState::StateFault, localErr);
        return false;
    }
    setState(id, DeviceState::StateGrabbing);
    return true;
}

bool HardwareRuntime::stopGrabbing(const ObjectId& id, std::string* err)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    if (!m_sol) {
        return false;
    }
    HardwareDevice* d = m_sol->findDevice(id);
    if (!d || d->kind != DeviceKind::DeviceCamera) {
        return false;
    }
    std::string vendor;
    std::string serial;
    if (!vendorSerialOf(*d, &vendor, &serial, err)) {
        return false;
    }
    std::string localErr;
    CameraLibMgr::instance().stopGrabbing(vendor, serial, &localErr);
    if (CameraLibMgr::instance().isOpen(vendor, serial)) {
        setState(id, DeviceState::StateConnected);
    } else {
        setState(id, DeviceState::StateDisconnected);
    }
    return true;
}

DeviceRuntimeState HardwareRuntime::state(const ObjectId& id) const
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    const std::map<std::string, DeviceRuntimeState>::const_iterator it = m_states.find(stateKey(id));
    if (it != m_states.end()) {
        return it->second;
    }
    DeviceRuntimeState st;
    st.deviceId = id;
    st.state = DeviceState::StateDisconnected;
    return st;
}

bool HardwareRuntime::applySettings(const ObjectId& id, std::string* err)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    if (!m_sol) {
        return false;
    }
    HardwareDevice* d = m_sol->findDevice(id);
    if (!d || d->kind != DeviceKind::DeviceCamera) {
        if (err) {
            *err = Translate::tr("不是相机");
        }
        return false;
    }
    d->syncParamsFromSettings();
    std::string vendor;
    std::string serial;
    if (!vendorSerialOf(*d, &vendor, &serial, err)) {
        return false;
    }
    if (!CameraLibMgr::instance().isOpen(vendor, serial)) {
        if (err) {
            *err = Translate::tr("相机未连接");
        }
        return false;
    }
    std::string localErr;
    CameraLibMgr::instance().setExposure(vendor, serial, d->cameraSettings.exposureUs, &localErr);
    CameraLibMgr::instance().setGain(vendor, serial, d->cameraSettings.gain, &localErr);
    CameraLibMgr::instance().setTriggerMode(vendor, serial, toCamTrigger(d->cameraSettings.triggerMode), &localErr);
    if (!d->cameraSettings.triggerSource.empty()) {
        CameraLibMgr::instance().setTriggerSource(vendor, serial, d->cameraSettings.triggerSource, &localErr);
    }
    if (d->cameraSettings.frameRate > 0.0) {
        CameraLibMgr::instance().setFrameRate(vendor, serial, d->cameraSettings.frameRate, &localErr);
    }
    return true;
}

bool HardwareRuntime::readBackSettings(const ObjectId& id, CameraSettings* out, std::string* err)
{
    if (!out || !m_sol) {
        return false;
    }
    HardwareDevice* d = m_sol->findDevice(id);
    if (!d || d->kind != DeviceKind::DeviceCamera) {
        if (err) {
            *err = Translate::tr("不是相机");
        }
        return false;
    }
    std::string vendor;
    std::string serial;
    if (!vendorSerialOf(*d, &vendor, &serial, err)) {
        return false;
    }
    if (!CameraLibMgr::instance().isOpen(vendor, serial)) {
        if (err) {
            *err = Translate::tr("相机未连接");
        }
        return false;
    }
    CameraSettings s = d->cameraSettings;
    double v = 0.0;
    if (CameraLibMgr::instance().getExposure(vendor, serial, &v, 0)) {
        s.exposureUs = v;
    }
    if (CameraLibMgr::instance().getGain(vendor, serial, &v, 0)) {
        s.gain = v;
    }
    if (CameraLibMgr::instance().getFrameRate(vendor, serial, &v, 0)) {
        s.frameRate = v;
    }
    CameraTriggerMode tm = CameraTriggerMode::Continuous;
    if (CameraLibMgr::instance().getTriggerMode(vendor, serial, &tm, 0)) {
        if (tm == CameraTriggerMode::Software) {
            s.triggerMode = CameraTriggerSetting::TriggerSoftware;
        } else if (tm == CameraTriggerMode::Hardware) {
            s.triggerMode = CameraTriggerSetting::TriggerHardware;
        } else {
            s.triggerMode = CameraTriggerSetting::TriggerContinuous;
        }
    }
    std::string src;
    if (CameraLibMgr::instance().getTriggerSource(vendor, serial, &src, 0)) {
        s.triggerSource = src;
    }
    int64_t w = 0;
    int64_t h = 0;
    if (CameraLibMgr::instance().getWidth(vendor, serial, &w, 0)) {
        s.roi.w = static_cast<int>(w);
    }
    if (CameraLibMgr::instance().getHeight(vendor, serial, &h, 0)) {
        s.roi.h = static_cast<int>(h);
    }
    *out = s;
    return true;
}

HsCommData::HsImage HardwareRuntime::grabOne(const ObjectId& id, int timeoutMs, std::string* err)
{
    ParamMap emptyOverrides;
    return grabOne(id, emptyOverrides, timeoutMs, err);
}

bool HardwareRuntime::applyParamOverrides(const ObjectId& id, const ParamMap& overrides, std::string* err)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    if (!m_sol) {
        if (err) {
            *err = Translate::tr("未绑定方案");
        }
        return false;
    }
    HardwareDevice* d = m_sol->findDevice(id);
    if (!d || d->kind != DeviceKind::DeviceCamera) {
        if (err) {
            *err = Translate::tr("不是相机");
        }
        return false;
    }
    std::string vendor;
    std::string serial;
    if (!vendorSerialOf(*d, &vendor, &serial, err)) {
        return false;
    }
    if (!CameraLibMgr::instance().isOpen(vendor, serial)) {
        if (err) {
            *err = Translate::tr("相机未连接");
        }
        return false;
    }
    CameraLibMgr& mgr = CameraLibMgr::instance();
    std::string localErr;
    if (overrides.contains("exposureUs") && !overrides.value("exposureUs").isNull()) {
        const double exposureUs = overrides.value("exposureUs").toDouble(0.0);
        if (exposureUs > 0.0) {
            if (!mgr.setExposure(vendor, serial, exposureUs, &localErr)) {
                if (err) {
                    *err = localErr.empty() ? Translate::tr("设置曝光失败") : localErr;
                }
                return false;
            }
        }
    }
    if (overrides.contains("gain") && !overrides.value("gain").isNull()) {
        if (!mgr.setGain(vendor, serial, overrides.value("gain").toDouble(0.0), &localErr)) {
            if (err) {
                *err = localErr.empty() ? Translate::tr("设置增益失败") : localErr;
            }
            return false;
        }
    }
    const std::string modeSym = overrides.value("triggerMode").toString();
    if (!modeSym.empty()) {
        CameraTriggerMode mode = CameraTriggerMode::Continuous;
        if (modeSym == "Software") {
            mode = CameraTriggerMode::Software;
        } else if (modeSym == "Hardware") {
            mode = CameraTriggerMode::Hardware;
        }
        const std::string src = overrides.value("triggerSource").toString();
        if (!src.empty() && mode == CameraTriggerMode::Hardware) {
            mgr.setTriggerSource(vendor, serial, src, &localErr);
        }
        if (!mgr.setTriggerMode(vendor, serial, mode, &localErr)) {
            if (err) {
                *err = localErr.empty() ? Translate::tr("设置触发模式失败") : localErr;
            }
            return false;
        }
    }
    m_appliedOverrides[stateKey(id)] = overrides;
    return true;
}

HsCommData::HsImage HardwareRuntime::grabOne(const ObjectId& id, const ParamMap& overrides, int timeoutMs, std::string* err)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    HsCommData::HsImage empty;
    if (!m_sol) {
        if (err) {
            *err = Translate::tr("未绑定方案");
        }
        return empty;
    }
    HardwareDevice* d = m_sol->findDevice(id);
    if (!d || d->kind != DeviceKind::DeviceCamera) {
        if (err) {
            *err = Translate::tr("不是相机");
        }
        return empty;
    }
    std::string vendor;
    std::string serial;
    if (!vendorSerialOf(*d, &vendor, &serial, err)) {
        return empty;
    }
    if (!CameraLibMgr::instance().isOpen(vendor, serial)) {
        if (!connect(id, err)) {
            return empty;
        }
    }
    const std::string key = stateKey(id);
    const bool wantOverride = hasCameraOverride(overrides);
    const std::map<std::string, ParamMap>::iterator appliedIt = m_appliedOverrides.find(key);
    const bool hadOverride = appliedIt != m_appliedOverrides.end() && hasCameraOverride(appliedIt->second);
    if (wantOverride) {
        if (!hadOverride || !overrideMapsEqual(appliedIt->second, overrides)) {
            if (!applyParamOverrides(id, overrides, err)) {
                return empty;
            }
        }
    } else if (hadOverride) {
        if (!applySettings(id, err)) {
            return empty;
        }
        m_appliedOverrides.erase(key);
    }
    if (!CameraLibMgr::instance().isGrabbing(vendor, serial)) {
        std::string localErr;
        if (!CameraLibMgr::instance().startGrabbing(vendor, serial, &localErr)) {
            if (err) {
                *err = localErr.empty() ? Translate::tr("开始取流失败") : localErr;
            }
            setState(id, DeviceState::StateFault, localErr);
            return empty;
        }
    }
    setState(id, DeviceState::StateGrabbing);
    const std::string modeSym = overrides.value("triggerMode").toString();
    CameraTriggerSetting effectiveTrigger = d->cameraSettings.triggerMode;
    if (modeSym == "Software") {
        effectiveTrigger = CameraTriggerSetting::TriggerSoftware;
    } else if (modeSym == "Hardware") {
        effectiveTrigger = CameraTriggerSetting::TriggerHardware;
    } else if (modeSym == "Continuous") {
        effectiveTrigger = CameraTriggerSetting::TriggerContinuous;
    }
    if (effectiveTrigger == CameraTriggerSetting::TriggerSoftware) {
        CameraLibMgr::instance().executeSoftwareTrigger(vendor, serial, 0);
    }
    ParamMap params;
    params.insert("vendor", vendor);
    params.insert("serialNumber", serial);
    DeviceRuntimeState& st = m_states[stateKey(id)];
    const HsCommData::HsImage img = CameraLibMgr::instance().grab(params, st.frameCount + 1, timeoutMs, err);
    if (!img.isNull()) {
        st.frameCount += 1;
    }
    return img;
}

HsCommData::HsImage HardwareRuntime::testGrab(const std::string& vendor, const std::string& serial, int timeoutMs, std::string* err)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    HsCommData::HsImage empty;
    if (vendor.empty() || serial.empty()) {
        if (err) {
            *err = Translate::tr("相机缺少厂商或序列号");
        }
        return empty;
    }
    CameraLibMgr& mgr = CameraLibMgr::instance();
    const bool wasOpen = mgr.isOpen(vendor, serial);
    ParamMap params;
    params.insert("vendor", vendor);
    params.insert("serialNumber", serial);
    if (!wasOpen) {
        std::string localErr;
        if (!mgr.openCamera(params, &localErr)) {
            if (err) {
                *err = localErr.empty() ? Translate::tr("打开相机失败") : localErr;
            }
            return empty;
        }
    }
    const bool wasGrabbing = mgr.isGrabbing(vendor, serial);
    if (!wasGrabbing) {
        std::string localErr;
        if (!mgr.startGrabbing(vendor, serial, &localErr)) {
            if (!wasOpen) {
                mgr.closeCamera(vendor, serial);
            }
            if (err) {
                *err = localErr.empty() ? Translate::tr("开始取流失败") : localErr;
            }
            return empty;
        }
    }
    const HsCommData::HsImage img = mgr.grab(params, 1, timeoutMs, err);
    if (!wasGrabbing) {
        mgr.stopGrabbing(vendor, serial, 0);
    }
    if (!wasOpen) {
        mgr.closeCamera(vendor, serial);
    }
    return img;
}

bool HardwareRuntime::softwareTrigger(const ObjectId& id, std::string* err)
{
    if (!m_sol) {
        return false;
    }
    HardwareDevice* d = m_sol->findDevice(id);
    if (!d || d->kind != DeviceKind::DeviceCamera) {
        return false;
    }
    std::string vendor;
    std::string serial;
    if (!vendorSerialOf(*d, &vendor, &serial, err)) {
        return false;
    }
    return CameraLibMgr::instance().executeSoftwareTrigger(vendor, serial, err);
}

HsCommData::HsImage HardwareRuntime::grabImageSource(const ObjectId& id, int64_t /*frameId*/, std::string* err)
{
    HsCommData::HsImage empty;
    if (!m_sol) {
        if (err) {
            *err = Translate::tr("未绑定方案");
        }
        return empty;
    }
    ImageSourceConfig* src = m_sol->findImageSource(id);
    if (!src) {
        if (err) {
            *err = Translate::tr("图源不存在");
        }
        return empty;
    }
    // 图源预览由界面层调用 VirtualCamFileSource；VisionCore 不依赖 VisionCamVirtual。
    if (err) {
        *err = Translate::tr("请在界面层使用仿真图源取图");
    }
    (void)src;
    return empty;
}

void HardwareRuntime::addStateListener(IDeviceStateListener* listener)
{
    if (!listener) {
        return;
    }
    for (size_t i = 0; i < m_listeners.size(); ++i) {
        if (m_listeners[i] == listener) {
            return;
        }
    }
    m_listeners.push_back(listener);
}

void HardwareRuntime::removeStateListener(IDeviceStateListener* listener)
{
    std::vector<IDeviceStateListener*> next;
    for (size_t i = 0; i < m_listeners.size(); ++i) {
        if (m_listeners[i] != listener) {
            next.push_back(m_listeners[i]);
        }
    }
    m_listeners.swap(next);
}

std::vector<std::string> HardwareRuntime::loadedCameraVendors() const
{
    CameraLibMgr::instance().ensureLoaded();
    return CameraLibMgr::instance().vendors();
}

bool HardwareRuntime::getFeatureInt(const ObjectId& id, const char* name, int64_t* value, std::string* err)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    HardwareDevice* d = m_sol ? m_sol->findDevice(id) : 0;
    std::string vendor, serial;
    if (!d || !vendorSerialOf(*d, &vendor, &serial, err)) return false;
    return CameraLibMgr::instance().getFeatureInt(vendor, serial, name, value, err);
}
bool HardwareRuntime::setFeatureInt(const ObjectId& id, const char* name, int64_t value, std::string* err)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    HardwareDevice* d = m_sol ? m_sol->findDevice(id) : 0;
    std::string vendor, serial;
    if (!d || !vendorSerialOf(*d, &vendor, &serial, err)) return false;
    return CameraLibMgr::instance().setFeatureInt(vendor, serial, name, value, err);
}
bool HardwareRuntime::getFeatureFloat(const ObjectId& id, const char* name, double* value, std::string* err)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    HardwareDevice* d = m_sol ? m_sol->findDevice(id) : 0;
    std::string vendor, serial;
    if (!d || !vendorSerialOf(*d, &vendor, &serial, err)) return false;
    return CameraLibMgr::instance().getFeatureFloat(vendor, serial, name, value, err);
}
bool HardwareRuntime::setFeatureFloat(const ObjectId& id, const char* name, double value, std::string* err)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    HardwareDevice* d = m_sol ? m_sol->findDevice(id) : 0;
    std::string vendor, serial;
    if (!d || !vendorSerialOf(*d, &vendor, &serial, err)) return false;
    return CameraLibMgr::instance().setFeatureFloat(vendor, serial, name, value, err);
}
bool HardwareRuntime::getFeatureBool(const ObjectId& id, const char* name, bool* value, std::string* err)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    HardwareDevice* d = m_sol ? m_sol->findDevice(id) : 0;
    std::string vendor, serial;
    if (!d || !vendorSerialOf(*d, &vendor, &serial, err)) return false;
    return CameraLibMgr::instance().getFeatureBool(vendor, serial, name, value, err);
}
bool HardwareRuntime::setFeatureBool(const ObjectId& id, const char* name, bool value, std::string* err)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    HardwareDevice* d = m_sol ? m_sol->findDevice(id) : 0;
    std::string vendor, serial;
    if (!d || !vendorSerialOf(*d, &vendor, &serial, err)) return false;
    return CameraLibMgr::instance().setFeatureBool(vendor, serial, name, value, err);
}
bool HardwareRuntime::getFeatureEnum(const ObjectId& id, const char* name, std::string* symbol, std::string* err)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    HardwareDevice* d = m_sol ? m_sol->findDevice(id) : 0;
    std::string vendor, serial;
    if (!d || !vendorSerialOf(*d, &vendor, &serial, err)) return false;
    return CameraLibMgr::instance().getFeatureEnum(vendor, serial, name, symbol, err);
}
bool HardwareRuntime::setFeatureEnum(const ObjectId& id, const char* name, const char* symbol, std::string* err)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    HardwareDevice* d = m_sol ? m_sol->findDevice(id) : 0;
    std::string vendor, serial;
    if (!d || !vendorSerialOf(*d, &vendor, &serial, err)) return false;
    return CameraLibMgr::instance().setFeatureEnum(vendor, serial, name, symbol, err);
}
bool HardwareRuntime::getFeatureString(const ObjectId& id, const char* name, std::string* value, std::string* err)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    HardwareDevice* d = m_sol ? m_sol->findDevice(id) : 0;
    std::string vendor, serial;
    if (!d || !vendorSerialOf(*d, &vendor, &serial, err)) return false;
    return CameraLibMgr::instance().getFeatureString(vendor, serial, name, value, err);
}
bool HardwareRuntime::setFeatureString(const ObjectId& id, const char* name, const char* value, std::string* err)
{
    std::lock_guard<std::recursive_mutex> lock(m_mutex);
    HardwareDevice* d = m_sol ? m_sol->findDevice(id) : 0;
    std::string vendor, serial;
    if (!d || !vendorSerialOf(*d, &vendor, &serial, err)) return false;
    return CameraLibMgr::instance().setFeatureString(vendor, serial, name, value, err);
}


}
