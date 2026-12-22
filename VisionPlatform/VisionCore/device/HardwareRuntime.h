/**
 * @file HardwareRuntime.h
 * @brief 进程单例硬件运行时：连接、状态、采图（相机经 CameraLibMgr）
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_HARDWARE_RUNTIME_H
#define VISION_HARDWARE_RUNTIME_H

#include "HardwareDevice.h"
#include "VisionCoreExport.h"
#include <HsCommData/HsImage.h>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace Vision {

struct Solution;
class HardwareConfigStore;

/** @brief 设备状态监听（界面可实现） */
class IDeviceStateListener {
public:
    virtual ~IDeviceStateListener() {}
    virtual void onDeviceStateChanged(const ObjectId& id, DeviceState state) = 0;
};

/**
 * @class HardwareRuntime
 * @brief 进程单例。界面与采集工具经此访问设备；相机转发 CameraLibMgr。
 */
class VISIONCORE_API HardwareRuntime {
public:
    static HardwareRuntime& instance();

    void bindSolution(Solution* solution);
    Solution* solution() const;

    std::vector<DiscoveredDevice> discover(DeviceKind kind);
    std::vector<DiscoveredDevice> discoverImageSources();

    bool connect(const ObjectId& id, std::string* err = 0);
    void disconnect(const ObjectId& id);
    bool startGrabbing(const ObjectId& id, std::string* err = 0);
    bool stopGrabbing(const ObjectId& id, std::string* err = 0);
    DeviceRuntimeState state(const ObjectId& id) const;

    bool applySettings(const ObjectId& id, std::string* err = 0);
    bool readBackSettings(const ObjectId& id, CameraSettings* out, std::string* err = 0);
    HsCommData::HsImage grabOne(const ObjectId& id, int timeoutMs, std::string* err = 0);
    /** @brief 采一帧并应用工具覆盖参数；保持连接与取流 */
    HsCommData::HsImage grabOne(const ObjectId& id, const ParamMap& overrides, int timeoutMs, std::string* err = 0);
    /** @brief 临时打开相机采一帧做连通测试；若原本已打开则不关闭 */
    HsCommData::HsImage testGrab(const std::string& vendor, const std::string& serial, int timeoutMs, std::string* err = 0);
    bool applyParamOverrides(const ObjectId& id, const ParamMap& overrides, std::string* err = 0);
    bool softwareTrigger(const ObjectId& id, std::string* err = 0);

    bool getFeatureInt(const ObjectId& id, const char* name, int64_t* value, std::string* err = 0);
    bool setFeatureInt(const ObjectId& id, const char* name, int64_t value, std::string* err = 0);
    bool getFeatureFloat(const ObjectId& id, const char* name, double* value, std::string* err = 0);
    bool setFeatureFloat(const ObjectId& id, const char* name, double value, std::string* err = 0);
    bool getFeatureBool(const ObjectId& id, const char* name, bool* value, std::string* err = 0);
    bool setFeatureBool(const ObjectId& id, const char* name, bool value, std::string* err = 0);
    bool getFeatureEnum(const ObjectId& id, const char* name, std::string* symbol, std::string* err = 0);
    bool setFeatureEnum(const ObjectId& id, const char* name, const char* symbol, std::string* err = 0);
    bool getFeatureString(const ObjectId& id, const char* name, std::string* value, std::string* err = 0);
    bool setFeatureString(const ObjectId& id, const char* name, const char* value, std::string* err = 0);

    /** @brief 仿真图源：按索引取一帧 */
    HsCommData::HsImage grabImageSource(const ObjectId& id, int64_t frameId, std::string* err = 0);

    void addStateListener(IDeviceStateListener* listener);
    void removeStateListener(IDeviceStateListener* listener);

    std::vector<std::string> loadedCameraVendors() const;

private:
    HardwareRuntime();
    ~HardwareRuntime();
    HardwareRuntime(const HardwareRuntime&);
    HardwareRuntime& operator=(const HardwareRuntime&);

    void setState(const ObjectId& id, DeviceState state, const std::string& errText = std::string());
    bool vendorSerialOf(const HardwareDevice& d, std::string* vendor, std::string* serial, std::string* err) const;
    void notify(const ObjectId& id, DeviceState state);

    Solution* m_sol;
    mutable std::recursive_mutex m_mutex;
    std::map<std::string, DeviceRuntimeState> m_states;
    std::map<std::string, ParamMap> m_appliedOverrides;
    std::vector<IDeviceStateListener*> m_listeners;
};

}

#endif
