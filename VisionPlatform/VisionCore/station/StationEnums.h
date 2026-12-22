/**
 * @file StationEnums.h
 * @brief 硬件设备种类（方案级台账顶层三类）
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_STATION_ENUMS_H
#define VISION_STATION_ENUMS_H
#include "VisionCoreExport.h"
#include <string>

namespace Vision {

/** @brief 硬件设备种类（方案级台账；文件夹/图像已迁到仿真图源） */
enum class DeviceKind {
    DeviceKindUndefined = -1,
    DeviceCamera = 0,
    DeviceControlCard = 1,
    DevicePlc = 2,
    DeviceFolder = 3,
    DeviceImage = 4,
    DeviceLight = 5,
    DeviceKindMax
};

/** @brief 相机后端：文件源或真相机 SDK（旧字段；format4 后文件源走 ImageSource） */
enum class CameraBackend {
    CameraBackendUndefined = -1,
    CameraBackendFile = 0,
    CameraBackendSdk = 1
};

/** @brief 仿真图源种类 */
enum class ImageSourceKind {
    SourceFolder = 0,
    SourceFileList = 1
};

/** @brief 设备传输接口 */
enum class DeviceTransport {
    TransportUnknown = 0,
    TransportUsb,
    TransportGigE,
    TransportCameraLink,
    TransportSerial,
    TransportTcp
};

/** @brief 相机触发模式（设备默认参数） */
enum class CameraTriggerSetting {
    TriggerContinuous = 0,
    TriggerSoftware = 1,
    TriggerHardware = 2
};

/** @brief 设备运行状态 */
enum class DeviceState {
    StateDisconnected = 0,
    StateConnecting,
    StateConnected,
    StateGrabbing,
    StateLost,
    StateFault
};

/** @brief 工站资源角色 */
enum class StationResourceRole {
    ResourceCapture = 0,
    ResourceLight,
    ResourcePlc,
    ResourceIo
};

/** @brief 工站内多条流程实例（JobCfg）的执行编排 */
enum class JobSchedule {
    ScheduleSequence = 0,
    ScheduleParallel
};

/** @brief 运行态多工站画面壳布局（方案级） */
enum class RuntimeStationLayout {
    RuntimeStationsTabs = 0,
    RuntimeStationsTiles = 1
};

VISIONCORE_API std::string deviceKindTitle(DeviceKind k);
VISIONCORE_API std::string cameraBackendTitle(CameraBackend b);
VISIONCORE_API std::string imageSourceKindTitle(ImageSourceKind k);
VISIONCORE_API std::string deviceStateTitle(DeviceState s);
VISIONCORE_API std::string deviceTransportTitle(DeviceTransport t);
VISIONCORE_API std::string cameraTriggerSettingTitle(CameraTriggerSetting m);
VISIONCORE_API std::string stationResourceRoleTitle(StationResourceRole r);

VISIONCORE_API std::string deviceKindToPersist(DeviceKind k);
VISIONCORE_API DeviceKind deviceKindFromPersist(const std::string& s, bool* ok = 0);
VISIONCORE_API std::string imageSourceKindToPersist(ImageSourceKind k);
VISIONCORE_API ImageSourceKind imageSourceKindFromPersist(const std::string& s, bool* ok = 0);
VISIONCORE_API std::string cameraTriggerSettingToPersist(CameraTriggerSetting m);
VISIONCORE_API CameraTriggerSetting cameraTriggerSettingFromPersist(const std::string& s, bool* ok = 0);
VISIONCORE_API std::string deviceTransportToPersist(DeviceTransport t);
VISIONCORE_API DeviceTransport deviceTransportFromPersist(const std::string& s, bool* ok = 0);
VISIONCORE_API std::string stationResourceRoleToPersist(StationResourceRole r);
VISIONCORE_API StationResourceRole stationResourceRoleFromPersist(const std::string& s, bool* ok = 0);

VISIONCORE_API void migrateLegacyDeviceKind(int legacyKind, DeviceKind* outKind, CameraBackend* outBackend);
VISIONCORE_API std::string scheduleTitle(JobSchedule s);
VISIONCORE_API JobSchedule jobScheduleFromInt(int v);
VISIONCORE_API std::string runtimeStationLayoutTitle(RuntimeStationLayout layout);
VISIONCORE_API RuntimeStationLayout runtimeStationLayoutFromInt(int v);

}

#endif
