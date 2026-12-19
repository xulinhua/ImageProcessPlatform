/**
 * @file VisionCalibExport.h
 * @brief 声明标定模块导出宏 VISION_CALIB_API，按是否编译本库选择导出或导入
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_CALIB_EXPORT_H
#define VISION_CALIB_EXPORT_H

#ifdef VISION_CALIB_EXPORTS
#define VISION_CALIB_API __declspec(dllexport)
#else
#define VISION_CALIB_API __declspec(dllimport)
#endif

#endif
