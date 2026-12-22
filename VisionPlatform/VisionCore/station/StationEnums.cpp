/**
 * @file StationEnums.cpp
 * @brief 实现硬件设备种类（方案级台账顶层三类）
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "StationEnums.h"
#include "CommTypes.h"
#include "Translate.h"

namespace Vision {

std::string deviceKindTitle(DeviceKind k)
{
    switch (k) {
    case DeviceKind::DeviceCamera: return Translate::tr("相机");
    case DeviceKind::DeviceLight: return Translate::tr("光源");
    case DeviceKind::DeviceControlCard: return Translate::tr("IO / 运动控制卡");
    case DeviceKind::DevicePlc: return Translate::tr("PLC");
    case DeviceKind::DeviceFolder: return Translate::tr("文件夹");
    case DeviceKind::DeviceImage: return Translate::tr("图像");
    default: return Translate::tr("未定义");
    }
}

std::string cameraBackendTitle(CameraBackend b)
{
    switch (b) {
    case CameraBackend::CameraBackendFile: return Translate::tr("文件源");
    case CameraBackend::CameraBackendSdk: return Translate::tr("真相机");
    default: return Translate::tr("未定");
    }
}

std::string imageSourceKindTitle(ImageSourceKind k)
{
    switch (k) {
    case ImageSourceKind::SourceFolder: return Translate::tr("文件夹");
    case ImageSourceKind::SourceFileList: return Translate::tr("图像列表");
    default: return Translate::tr("未知");
    }
}

std::string deviceStateTitle(DeviceState s)
{
    switch (s) {
    case DeviceState::StateConnecting: return Translate::tr("连接中");
    case DeviceState::StateConnected: return Translate::tr("已连接");
    case DeviceState::StateGrabbing: return Translate::tr("取流中");
    case DeviceState::StateLost: return Translate::tr("已断开");
    case DeviceState::StateFault: return Translate::tr("故障");
    default: return Translate::tr("未连接");
    }
}

std::string deviceTransportTitle(DeviceTransport t)
{
    switch (t) {
    case DeviceTransport::TransportUsb: return "USB";
    case DeviceTransport::TransportGigE: return "GigE";
    case DeviceTransport::TransportCameraLink: return "CameraLink";
    case DeviceTransport::TransportSerial: return "Serial";
    case DeviceTransport::TransportTcp: return "TCP";
    default: return Translate::tr("未知");
    }
}

std::string cameraTriggerSettingTitle(CameraTriggerSetting m)
{
    switch (m) {
    case CameraTriggerSetting::TriggerContinuous: return Translate::tr("连续");
    case CameraTriggerSetting::TriggerSoftware: return Translate::tr("软触发");
    case CameraTriggerSetting::TriggerHardware: return Translate::tr("硬触发");
    default: return Translate::tr("连续");
    }
}

std::string stationResourceRoleTitle(StationResourceRole r)
{
    switch (r) {
    case StationResourceRole::ResourceCapture: return Translate::tr("采集");
    case StationResourceRole::ResourceLight: return Translate::tr("光源");
    case StationResourceRole::ResourcePlc: return Translate::tr("PLC");
    case StationResourceRole::ResourceIo: return Translate::tr("IO");
    default: return Translate::tr("采集");
    }
}

std::string deviceKindToPersist(DeviceKind k)
{
    switch (k) {
    case DeviceKind::DeviceCamera: return "camera";
    case DeviceKind::DeviceLight: return "light";
    case DeviceKind::DeviceControlCard: return "ioMotion";
    case DeviceKind::DevicePlc: return "plc";
    case DeviceKind::DeviceFolder: return "folder";
    case DeviceKind::DeviceImage: return "image";
    default: return "undefined";
    }
}

DeviceKind deviceKindFromPersist(const std::string& s, bool* ok)
{
    if (ok) {
        *ok = true;
    }
    if (s == "camera") return DeviceKind::DeviceCamera;
    if (s == "light") return DeviceKind::DeviceLight;
    if (s == "ioMotion" || s == "controlCard") return DeviceKind::DeviceControlCard;
    if (s == "plc") return DeviceKind::DevicePlc;
    if (s == "folder") return DeviceKind::DeviceFolder;
    if (s == "image") return DeviceKind::DeviceImage;
    if (ok) {
        *ok = false;
    }
    return DeviceKind::DeviceKindUndefined;
}

std::string imageSourceKindToPersist(ImageSourceKind k)
{
    return k == ImageSourceKind::SourceFileList ? "fileList" : "folder";
}

ImageSourceKind imageSourceKindFromPersist(const std::string& s, bool* ok)
{
    if (ok) {
        *ok = true;
    }
    if (s == "fileList" || s == "image") return ImageSourceKind::SourceFileList;
    if (s == "folder") return ImageSourceKind::SourceFolder;
    if (ok) {
        *ok = false;
    }
    return ImageSourceKind::SourceFolder;
}

std::string cameraTriggerSettingToPersist(CameraTriggerSetting m)
{
    switch (m) {
    case CameraTriggerSetting::TriggerContinuous: return "continuous";
    case CameraTriggerSetting::TriggerHardware: return "hardware";
    default: return "software";
    }
}

CameraTriggerSetting cameraTriggerSettingFromPersist(const std::string& s, bool* ok)
{
    if (ok) {
        *ok = true;
    }
    if (s == "continuous" || s == "Continuous") return CameraTriggerSetting::TriggerContinuous;
    if (s == "hardware" || s == "Hardware") return CameraTriggerSetting::TriggerHardware;
    if (s == "software" || s == "Software") return CameraTriggerSetting::TriggerSoftware;
    if (ok) {
        *ok = false;
    }
    return CameraTriggerSetting::TriggerSoftware;
}

std::string deviceTransportToPersist(DeviceTransport t)
{
    switch (t) {
    case DeviceTransport::TransportUsb: return "usb";
    case DeviceTransport::TransportGigE: return "gige";
    case DeviceTransport::TransportCameraLink: return "cameralink";
    case DeviceTransport::TransportSerial: return "serial";
    case DeviceTransport::TransportTcp: return "tcp";
    default: return "unknown";
    }
}

DeviceTransport deviceTransportFromPersist(const std::string& s, bool* ok)
{
    if (ok) {
        *ok = true;
    }
    if (s == "usb" || s == "USB") return DeviceTransport::TransportUsb;
    if (s == "gige" || s == "GigE") return DeviceTransport::TransportGigE;
    if (s == "cameralink" || s == "CameraLink") return DeviceTransport::TransportCameraLink;
    if (s == "serial" || s == "Serial") return DeviceTransport::TransportSerial;
    if (s == "tcp" || s == "TCP") return DeviceTransport::TransportTcp;
    if (ok) {
        *ok = false;
    }
    return DeviceTransport::TransportUnknown;
}

std::string stationResourceRoleToPersist(StationResourceRole r)
{
    switch (r) {
    case StationResourceRole::ResourceLight: return "light";
    case StationResourceRole::ResourcePlc: return "plc";
    case StationResourceRole::ResourceIo: return "io";
    default: return "capture";
    }
}

StationResourceRole stationResourceRoleFromPersist(const std::string& s, bool* ok)
{
    if (ok) {
        *ok = true;
    }
    if (s == "light") return StationResourceRole::ResourceLight;
    if (s == "plc") return StationResourceRole::ResourcePlc;
    if (s == "io") return StationResourceRole::ResourceIo;
    if (s == "capture") return StationResourceRole::ResourceCapture;
    if (ok) {
        *ok = false;
    }
    return StationResourceRole::ResourceCapture;
}

void migrateLegacyDeviceKind(int legacyKind, DeviceKind* outKind, CameraBackend* outBackend)
{
    if (!outKind || !outBackend) {
        return;
    }
    *outBackend = CameraBackend::CameraBackendUndefined;
    switch (legacyKind) {
    case 0:
        *outKind = DeviceKind::DeviceCamera;
        *outBackend = CameraBackend::CameraBackendSdk;
        break;
    case 1:
        *outKind = DeviceKind::DeviceCamera;
        *outBackend = CameraBackend::CameraBackendFile;
        break;
    case 2:
        *outKind = DeviceKind::DeviceControlCard;
        break;
    case 3:
        *outKind = DeviceKind::DeviceControlCard;
        break;
    case 4:
        *outKind = DeviceKind::DevicePlc;
        break;
    default:
        *outKind = DeviceKind::DeviceKindUndefined;
        break;
    }
}

std::string scheduleTitle(JobSchedule s)
{
    return s == JobSchedule::ScheduleParallel ? Translate::tr("并行") : Translate::tr("串行");
}

JobSchedule jobScheduleFromInt(int v)
{
    return v == static_cast<int>(JobSchedule::ScheduleParallel)
        ? JobSchedule::ScheduleParallel
        : JobSchedule::ScheduleSequence;
}

std::string runtimeStationLayoutTitle(RuntimeStationLayout layout)
{
    return layout == RuntimeStationLayout::RuntimeStationsTiles
        ? Translate::tr("拼贴")
        : Translate::tr("分页签");
}

RuntimeStationLayout runtimeStationLayoutFromInt(int v)
{
    return v == static_cast<int>(RuntimeStationLayout::RuntimeStationsTiles)
        ? RuntimeStationLayout::RuntimeStationsTiles
        : RuntimeStationLayout::RuntimeStationsTabs;
}

std::string commChannelTypeTitle(CommChannelType t)
{
    switch (t) {
    case CommChannelType::CommSerial: return Translate::tr("串口");
    case CommChannelType::CommTcpClient: return Translate::tr("TCP客户端");
    case CommChannelType::CommTcpServer: return Translate::tr("TCP服务端");
    case CommChannelType::CommUdp: return Translate::tr("UDP");
    case CommChannelType::CommHttp: return Translate::tr("HTTP");
    case CommChannelType::CommWebSocket: return Translate::tr("WebSocket");
    default: return Translate::tr("串口");
    }
}

}
