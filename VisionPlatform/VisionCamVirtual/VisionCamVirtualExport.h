/**
 * @file VisionCamVirtualExport.h
 * @brief VisionCamVirtual.dll 导出宏（虚拟相机）
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_CAM_VIRTUAL_EXPORT_H
#define VISION_CAM_VIRTUAL_EXPORT_H

#ifdef VISION_CAM_VIRTUAL_EXPORTS
#define VISION_CAM_VIRTUAL_API __declspec(dllexport)
#else
#define VISION_CAM_VIRTUAL_API __declspec(dllimport)
#endif

#endif
