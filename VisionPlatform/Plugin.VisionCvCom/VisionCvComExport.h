/**
 * @file VisionCvComExport.h
 * @brief 定义 OpenCV 插件动态库的导出与导入宏 VISION_CVCOM_API
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_CVCOM_EXPORT_H
#define VISION_CVCOM_EXPORT_H

#ifdef VISION_CVCOM_EXPORTS
#define VISION_CVCOM_API __declspec(dllexport)
#else
#define VISION_CVCOM_API __declspec(dllimport)
#endif

#endif
