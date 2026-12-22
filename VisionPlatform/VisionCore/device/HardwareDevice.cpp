/**
 * @file HardwareDevice.cpp
 * @brief 硬件设备结构化参数与 ParamMap 互相同步
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "HardwareDevice.h"

namespace Vision {

namespace {

std::string triggerModeToLegacy(CameraTriggerSetting m)
{
    switch (m) {
    case CameraTriggerSetting::TriggerContinuous: return "Continuous";
    case CameraTriggerSetting::TriggerHardware: return "Hardware";
    default: return "Software";
    }
}

CameraTriggerSetting triggerModeFromLegacy(const std::string& s)
{
    if (s == "Continuous" || s == "continuous") {
        return CameraTriggerSetting::TriggerContinuous;
    }
    if (s == "Hardware" || s == "hardware") {
        return CameraTriggerSetting::TriggerHardware;
    }
    return CameraTriggerSetting::TriggerSoftware;
}

DeviceTransport transportFromHint(const std::string& hint)
{
    const std::string h = hint;
    if (h.find("USB") != std::string::npos || h.find("usb") != std::string::npos) {
        return DeviceTransport::TransportUsb;
    }
    if (h.find("GigE") != std::string::npos || h.find("gige") != std::string::npos) {
        return DeviceTransport::TransportGigE;
    }
    return DeviceTransport::TransportUnknown;
}

} // namespace

void HardwareDevice::syncParamsFromSettings()
{
    if (kind == DeviceKind::DeviceCamera) {
        defaultParams.insert("vendor", identity.vendor);
        defaultParams.insert("model", identity.model);
        defaultParams.insert("serialNumber", identity.serialNumber);
        defaultParams.insert("exposureUs", cameraSettings.exposureUs);
        defaultParams.insert("gain", cameraSettings.gain);
        defaultParams.insert("triggerMode", triggerModeToLegacy(cameraSettings.triggerMode));
        defaultParams.insert("triggerSource", cameraSettings.triggerSource);
        defaultParams.insert("triggerDelayUs", cameraSettings.triggerDelayUs);
        defaultParams.insert("frameRate", cameraSettings.frameRate);
        defaultParams.insert("pixelFormat", cameraSettings.pixelFormat);
        defaultParams.insert("roiX", cameraSettings.roi.x);
        defaultParams.insert("roiY", cameraSettings.roi.y);
        defaultParams.insert("roiW", cameraSettings.roi.w);
        defaultParams.insert("roiH", cameraSettings.roi.h);
        defaultParams.insert("bufferCount", cameraSettings.bufferCount);
        defaultParams.insert("grabTimeoutMs", cameraSettings.grabTimeoutMs);
        defaultParams.insert("reconnectEnabled", cameraSettings.reconnect.enabled);
        defaultParams.insert("reconnectIntervalMs", cameraSettings.reconnect.intervalMs);
        defaultParams.insert("reconnectMaxCount", cameraSettings.reconnect.maxCount);
        if (!driverId.empty()) {
            defaultParams.insert("driverId", driverId);
        }
        cameraBackend = CameraBackend::CameraBackendSdk;
    } else if (kind == DeviceKind::DevicePlc) {
        defaultParams.insert("commChannelId", plcSettings.commChannelId);
        defaultParams.insert("slaveId", plcSettings.slaveId);
    } else if (kind == DeviceKind::DeviceLight) {
        defaultParams.insert("channelCount", lightSettings.channelCount);
        defaultParams.insert("triggerMode", lightSettings.triggerMode);
        defaultParams.insert("controllerId", lightSettings.controllerId);
    } else if (kind == DeviceKind::DeviceControlCard) {
        defaultParams.insert("cardIndex", ioMotionSettings.cardIndex);
        defaultParams.insert("address", ioMotionSettings.address);
        if (!identity.address.empty()) {
            defaultParams.insert("address", identity.address);
        }
    }
    defaultParams.insert("enabled", enabled);
    defaultParams.insert("autoConnect", autoConnect);
    if (!note.empty()) {
        defaultParams.insert("note", note);
    }
}

void HardwareDevice::syncSettingsFromParams()
{
    enabled = defaultParams.value("enabled").toBool(true);
    autoConnect = defaultParams.value("autoConnect").toBool(true);
    note = defaultParams.value("note").toString();
    driverId = defaultParams.value("driverId").toString();

    if (kind == DeviceKind::DeviceCamera || kind == DeviceKind::DeviceFolder || kind == DeviceKind::DeviceImage) {
        identity.vendor = defaultParams.value("vendor").toString();
        if (identity.vendor.empty()) {
            identity.vendor = defaultParams.value("cameraVendor").toString();
        }
        identity.model = defaultParams.value("model").toString();
        identity.serialNumber = defaultParams.value("serialNumber").toString();
        if (identity.serialNumber.empty()) {
            identity.serialNumber = defaultParams.value("serial").toString();
        }
        identity.transport = transportFromHint(defaultParams.value("interface").toString());
        if (identity.transport == DeviceTransport::TransportUnknown) {
            identity.transport = transportFromHint(defaultParams.value("transport").toString());
        }
        cameraSettings.exposureUs = defaultParams.value("exposureUs").toDouble(10000.0);
        cameraSettings.gain = defaultParams.value("gain").toDouble(0.0);
        cameraSettings.triggerMode = triggerModeFromLegacy(defaultParams.value("triggerMode").toString());
        cameraSettings.triggerSource = defaultParams.value("triggerSource").toString();
        if (cameraSettings.triggerSource.empty()) {
            cameraSettings.triggerSource = "Software";
        }
        cameraSettings.triggerDelayUs = defaultParams.value("triggerDelayUs").toDouble(0.0);
        cameraSettings.frameRate = defaultParams.value("frameRate").toDouble(0.0);
        cameraSettings.pixelFormat = defaultParams.value("pixelFormat").toString();
        if (cameraSettings.pixelFormat.empty()) {
            cameraSettings.pixelFormat = "Mono8";
        }
        cameraSettings.roi.x = defaultParams.value("roiX").toInt(0);
        cameraSettings.roi.y = defaultParams.value("roiY").toInt(0);
        cameraSettings.roi.w = defaultParams.value("roiW").toInt(0);
        cameraSettings.roi.h = defaultParams.value("roiH").toInt(0);
        cameraSettings.bufferCount = defaultParams.value("bufferCount").toInt(8);
        cameraSettings.grabTimeoutMs = defaultParams.value("grabTimeoutMs").toInt(5000);
        cameraSettings.reconnect.enabled = defaultParams.value("reconnectEnabled").toBool(true);
        cameraSettings.reconnect.intervalMs = defaultParams.value("reconnectIntervalMs").toInt(2000);
        cameraSettings.reconnect.maxCount = defaultParams.value("reconnectMaxCount").toInt(0);
        if (driverId.empty() && !identity.vendor.empty()) {
            driverId = std::string("cam.") + identity.vendor;
        }
    }

    if (kind == DeviceKind::DevicePlc) {
        plcSettings.commChannelId = defaultParams.value("commChannelId").toString();
        plcSettings.slaveId = defaultParams.value("slaveId").toInt(1);
    }
    if (kind == DeviceKind::DeviceLight) {
        lightSettings.channelCount = defaultParams.value("channelCount").toInt(1);
        lightSettings.triggerMode = defaultParams.value("triggerMode").toString();
        lightSettings.controllerId = defaultParams.value("controllerId").toString();
    }
    if (kind == DeviceKind::DeviceControlCard) {
        ioMotionSettings.cardIndex = defaultParams.value("cardIndex").toInt(0);
        ioMotionSettings.address = defaultParams.value("address").toString();
        identity.address = ioMotionSettings.address;
        identity.vendor = defaultParams.value("vendor").toString();
    }
}

}
