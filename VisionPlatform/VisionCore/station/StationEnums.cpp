/**
 * @file StationEnums.cpp
 * @brief StationEnums 实现
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "StationEnums.h"
#include "CommTypes.h"
#include "Translate.h"

namespace Vision {

// 设备种类界面显示名
std::string deviceKindTitle(DeviceKind k)
{
    switch (k) {
    case DeviceKind::DeviceCamera: return Translate::tr("相机");
    case DeviceKind::DeviceControlCard: return Translate::tr("控制卡");
    case DeviceKind::DevicePlc: return Translate::tr("PLC");
    case DeviceKind::DeviceFolder: return Translate::tr("文件夹");
    case DeviceKind::DeviceImage: return Translate::tr("图像");
    default: return Translate::tr("相机");
    }
}

// 相机后端显示名
std::string cameraBackendTitle(CameraBackend b)
{
    switch (b) {
    case CameraBackend::CameraBackendFile: return Translate::tr("文件源");
    case CameraBackend::CameraBackendSdk: return Translate::tr("真相机");
    default: return Translate::tr("文件源");
    }
}

// 旧 kind：0相机 1IO 2光源 3PLC 4文件 → 新三类
void migrateLegacyDeviceKind(int legacyKind, DeviceKind* outKind, CameraBackend* outBackend)
{
    if (!outKind || !outBackend) {
        return;
    }
    *outBackend = CameraBackend::CameraBackendFile;
    switch (legacyKind) {
    case 0: // DeviceCamera
        *outKind = DeviceKind::DeviceCamera;
        *outBackend = CameraBackend::CameraBackendSdk;
        break;
    case 1: // DeviceIo
    case 2: // DeviceLight
        *outKind = DeviceKind::DeviceControlCard;
        break;
    case 3: // DevicePlc
        *outKind = DeviceKind::DevicePlc;
        break;
    case 4: // DeviceFile
        *outKind = DeviceKind::DeviceFolder;
        *outBackend = CameraBackend::CameraBackendFile;
        break;
    default:
        *outKind = DeviceKind::DeviceFolder;
        *outBackend = CameraBackend::CameraBackendFile;
        break;
    }
}

// 工站 JobCfg 编排显示名
std::string scheduleTitle(JobSchedule s)
{
    switch (s) {
    case JobSchedule::ScheduleParallel: return Translate::tr("并行");
    case JobSchedule::ScheduleSequence: return Translate::tr("串行");
    default:               return Translate::tr("串行");
    }
}

// 整数转工站编排
JobSchedule jobScheduleFromInt(int v)
{
    if (v == static_cast<int>(JobSchedule::ScheduleParallel)) {
        return JobSchedule::ScheduleParallel;
    }
    return JobSchedule::ScheduleSequence;
}

// 多工站画面布局显示名
std::string runtimeStationLayoutTitle(RuntimeStationLayout layout)
{
    switch (layout) {
    case RuntimeStationLayout::RuntimeStationsTiles: return Translate::tr("一屏拼贴");
    case RuntimeStationLayout::RuntimeStationsTabs:  return Translate::tr("分页签");
    default:                   return Translate::tr("分页签");
    }
}

// 整数转多工站布局
RuntimeStationLayout runtimeStationLayoutFromInt(int v)
{
    if (v == static_cast<int>(RuntimeStationLayout::RuntimeStationsTiles)) {
        return RuntimeStationLayout::RuntimeStationsTiles;
    }
    return RuntimeStationLayout::RuntimeStationsTabs;
}

// 通道类型显示名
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
