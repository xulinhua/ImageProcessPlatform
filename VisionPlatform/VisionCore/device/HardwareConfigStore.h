/**
 * @file HardwareConfigStore.h
 * @brief 方案内硬件与仿真图源配置的增删改查、引用检查
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_HARDWARE_CONFIG_STORE_H
#define VISION_HARDWARE_CONFIG_STORE_H

#include "HardwareDevice.h"
#include "VisionCoreExport.h"
#include <string>
#include <vector>

namespace Vision {

struct Solution;
struct StationCfg;

/**
 * @class HardwareConfigStore
 * @brief 绑定到一份 Solution，提供设备/图源配置访问与引用检查
 */
class VISIONCORE_API HardwareConfigStore {
public:
    explicit HardwareConfigStore(Solution* solution);

    std::vector<HardwareDevice>& devices();
    const std::vector<HardwareDevice>& devices() const;
    std::vector<ImageSourceConfig>& imageSources();
    const std::vector<ImageSourceConfig>& imageSources() const;

    HardwareDevice* findDevice(const ObjectId& id);
    const HardwareDevice* findDevice(const ObjectId& id) const;
    ImageSourceConfig* findImageSource(const ObjectId& id);
    const ImageSourceConfig* findImageSource(const ObjectId& id) const;

    bool isNameTaken(const std::string& name, const ObjectId& exceptId = ObjectId()) const;
    std::string makeUniqueName(const std::string& base) const;

    bool addDevice(const HardwareDevice& device, std::string* err);
    bool updateDevice(const HardwareDevice& device, std::string* err);
    bool addImageSource(const ImageSourceConfig& source, std::string* err);
    bool updateImageSource(const ImageSourceConfig& source, std::string* err);

    std::vector<ReferenceInfo> referencesOf(const ObjectId& id) const;
    bool remove(const ObjectId& id, RemovePolicy policy, std::string* err);

    /** @brief 工站是否勾选该相机（未排除即勾选） */
    bool isCameraAllowedForStation(const StationCfg& station, const ObjectId& cameraId) const;
    /** @brief 列出工站可用相机 */
    std::vector<ObjectId> allowedCamerasForStation(const StationCfg& station) const;
    /** @brief 设置工站排除/勾选；取消勾选前可先查引用 */
    bool setCameraExcluded(StationCfg* station, const ObjectId& cameraId, bool excluded, std::string* err);
    /** @brief 删除相机后清理各工站排除记录 */
    void cleanupCameraScope(const ObjectId& cameraId);

    Solution* solution() const;

private:
    Solution* m_sol;
};

}

#endif
