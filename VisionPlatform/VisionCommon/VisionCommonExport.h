/**
 * @file VisionCommonExport.h
 * @brief 声明公共模块导出宏 VISION_COMMON_API，按是否编译本库选择导出或导入
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_COMMON_EXPORT_H
#define VISION_COMMON_EXPORT_H

#ifdef VISION_COMMON_EXPORTS
#define VISION_COMMON_API __declspec(dllexport)
#else
#define VISION_COMMON_API __declspec(dllimport)
#endif

#endif
