/**
 * @file CameraPluginEntry.h
 * @brief 相机厂商 DLL 的 C 导出约定（无每厂商工厂类）
 * @author Hoson
 *
 * 每个 plugins\\cameras\\Plugin.Cam.*.dll 须导出：
 * @code
 * VISION_CAM_PLUGIN_EXPORT int VisionCamPlugin_apiVersion();
 * VISION_CAM_PLUGIN_EXPORT const char* VisionCamPlugin_vendorId();
 * VISION_CAM_PLUGIN_EXPORT const char* VisionCamPlugin_displayName();
 * VISION_CAM_PLUGIN_EXPORT void VisionCamPlugin_enumerate(std::vector<Vision::CameraDeviceInfo>* out);
 * VISION_CAM_PLUGIN_EXPORT Vision::ICamera* VisionCamPlugin_createCamera();
 * @endcode
 *
 * CameraLibMgr 在 LoadLibrary 后 GetProcAddress 上述符号并缓存函数指针。
 * 进程内仅有一个管理单例 CameraLibMgr，无 HuarayCameraFactory / HikCameraFactory。
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_CAMERA_PLUGIN_ENTRY_H
#define VISION_CAMERA_PLUGIN_ENTRY_H

#include "ICamera.h"
#include <vector>

#ifdef _WIN32
#define VISION_CAM_PLUGIN_EXPORT extern "C" __declspec(dllexport)
#else
#define VISION_CAM_PLUGIN_EXPORT extern "C"
#endif

#endif
