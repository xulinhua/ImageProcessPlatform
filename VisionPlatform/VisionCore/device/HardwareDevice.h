/**
 * @file HardwareDevice.h
 * @brief 硬件设备与仿真图源配置（方案级）
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_HARDWARE_DEVICE_H
#define VISION_HARDWARE_DEVICE_H

#include "VisionCoreExport.h"
#include "ObjectId.h"
#include "ParamValue.h"
#include "StationEnums.h"
#include <map>
#include <string>
#include <vector>

namespace Vision {

/** @brief 设备物理身份 */
struct DeviceIdentity {
    std::string vendor;
    std::string model;
    std::string serialNumber;
    DeviceTransport transport;
    std::string address;
    std::string userDefinedName;

    DeviceIdentity()
        : transport(DeviceTransport::TransportUnknown)
    {}
};

/** @brief ROI */
struct CameraRoi {
    int x;
    int y;
    int w;
    int h;

    CameraRoi()
        : x(0)
        , y(0)
        , w(0)
        , h(0)
    {}
};

/** @brief 自动重连 */
struct ReconnectPolicy {
    bool enabled;
    int intervalMs;
    int maxCount;

    ReconnectPolicy()
        : enabled(true)
        , intervalMs(2000)
        , maxCount(0)
    {}
};

/** @brief 相机默认参数（随方案保存） */
struct CameraSettings {
    double exposureUs;
    double gain;
    CameraTriggerSetting triggerMode;
    std::string triggerSource;
    double triggerDelayUs;
    double frameRate;
    std::string pixelFormat;
    CameraRoi roi;
    int bufferCount;
    int grabTimeoutMs;
    ReconnectPolicy reconnect;
    std::map<std::string, std::string> vendorFeatures;

    CameraSettings()
        : exposureUs(10000.0)
        , gain(0.0)
        , triggerMode(CameraTriggerSetting::TriggerSoftware)
        , triggerSource("Software")
        , triggerDelayUs(0.0)
        , frameRate(0.0)
        , pixelFormat("Mono8")
        , bufferCount(8)
        , grabTimeoutMs(5000)
    {}
};

/** @brief PLC 设置 */
struct PlcSettings {
    std::string commChannelId;
    int slaveId;

    PlcSettings()
        : slaveId(1)
    {}
};

/** @brief 光源设置（无驱动时仅保存配置） */
struct LightSettings {
    int channelCount;
    std::vector<int> channelBrightness;
    std::string triggerMode;
    std::string controllerId;

    LightSettings()
        : channelCount(1)
    {}
};

/** @brief IO/运动控制卡设置（无驱动时仅保存配置） */
struct IoMotionSettings {
    int cardIndex;
    std::string address;

    IoMotionSettings()
        : cardIndex(0)
    {}
};

/** @class DeviceRef @brief 工站绑定的设备引用（旧字段，迁移后仍可读） */
struct DeviceRef {
    ObjectId deviceId;
    bool enabled;

    DeviceRef()
        : enabled(true)
    {}
};

/** @brief 工站资源分配（format 4） */
struct StationResourceBinding {
    StationResourceRole role;
    ObjectId targetId;
    bool enabled;

    StationResourceBinding()
        : role(StationResourceRole::ResourceCapture)
        , enabled(true)
    {}
};

/**
 * @brief 工站可用相机范围
 * 未出现在 excludedCameraIds 中的相机视为已勾选；新登记相机自动勾选。
 */
struct StationCameraScope {
    std::vector<ObjectId> excludedCameraIds;
    bool customized;

    StationCameraScope()
        : customized(false)
    {}
};

/** @brief 设备运行时状态（不入方案） */
struct DeviceRuntimeState {
    ObjectId deviceId;
    DeviceState state;
    bool present;
    int lastErrorCode;
    std::string lastErrorText;
    std::string connectedAt;
    std::string lastFrameAt;
    int64_t frameCount;
    int64_t dropCount;
    int reconnectCount;

    DeviceRuntimeState()
        : state(DeviceState::StateDisconnected)
        , present(false)
        , lastErrorCode(0)
        , frameCount(0)
        , dropCount(0)
        , reconnectCount(0)
    {}
};

/** @brief 发现的设备候选 */
struct DiscoveredDevice {
    std::string key;
    std::string title;
    std::string vendor;
    std::string model;
    std::string serialNumber;
    DeviceTransport transport;
    std::string driverId;
    ParamMap params;
    ObjectId alreadyRegisteredId;

    DiscoveredDevice()
        : transport(DeviceTransport::TransportUnknown)
    {}
};

/** @class HardwareDevice @brief 方案级硬件设备台账项 */
struct HardwareDevice {
    ObjectId id;
    std::string name;
    DeviceKind kind;
    CameraBackend cameraBackend;
    std::string driverId;
    bool enabled;
    bool autoConnect;
    std::string note;
    DeviceIdentity identity;
    CameraSettings cameraSettings;
    PlcSettings plcSettings;
    LightSettings lightSettings;
    IoMotionSettings ioMotionSettings;
    ParamMap defaultParams;

    HardwareDevice()
        : kind(DeviceKind::DeviceKindUndefined)
        , cameraBackend(CameraBackend::CameraBackendUndefined)
        , enabled(true)
        , autoConnect(true)
    {}

    /** @brief 把结构化设置写回 defaultParams，供旧调用方读取 */
    VISIONCORE_API void syncParamsFromSettings();
    /** @brief 从 defaultParams 填充结构化设置（迁移用） */
    VISIONCORE_API void syncSettingsFromParams();
};

/** @brief 仿真图源（不是硬件） */
struct ImageSourceConfig {
    ObjectId id;
    std::string name;
    bool enabled;
    ImageSourceKind sourceKind;
    std::string folder;
    std::vector<std::string> files;
    bool loop;
    std::string sortMode;

    ImageSourceConfig()
        : enabled(true)
        , sourceKind(ImageSourceKind::SourceFolder)
        , loop(true)
        , sortMode("name")
    {}
};

/** @brief 引用信息（删除前检查） */
struct ReferenceInfo {
    std::string type;
    std::string location;
    std::string usage;
    ObjectId ownerId;
};

/** @brief 删除策略 */
enum class RemovePolicy {
    RemoveRejectIfReferenced = 0,
    RemoveForce
};

}

#endif
