/**
 * @file VisionCamExport.h
 * @brief VisionCam.dll 导出宏（相机基类 DLL）
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_CAM_BASE_EXPORT_H
#define VISION_CAM_BASE_EXPORT_H

#ifdef VISION_CAM_BASE_EXPORTS
#define VISION_CAM_BASE_API __declspec(dllexport)
#else
#define VISION_CAM_BASE_API __declspec(dllimport)
#endif

#endif
