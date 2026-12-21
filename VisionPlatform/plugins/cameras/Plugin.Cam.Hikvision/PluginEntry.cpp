/**
 * @file PluginEntry.cpp
 * @brief 海康相机插件 C 导出（无厂商工厂类）
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "CameraPluginEntry.h"
#include "HikCamera.h"

// 插件 API 版本
VISION_CAM_PLUGIN_EXPORT int VisionCamPlugin_apiVersion()
{
    return 1;
}

// 厂商键
VISION_CAM_PLUGIN_EXPORT const char* VisionCamPlugin_vendorId()
{
    return "hikvision";
}

// 界面显示名
VISION_CAM_PLUGIN_EXPORT const char* VisionCamPlugin_displayName()
{
    return "Hikvision";
}

// 枚举本机该厂商相机
VISION_CAM_PLUGIN_EXPORT void VisionCamPlugin_enumerate(std::vector<Vision::CameraDeviceInfo>* out)
{
    if (!out) {
        return;
    }
    *out = Vision::HikCamera::enumerateDevices();
}

// 创建该厂商相机实例（所有权交给调用方）
VISION_CAM_PLUGIN_EXPORT Vision::ICamera* VisionCamPlugin_createCamera()
{
    return new Vision::HikCamera();
}
