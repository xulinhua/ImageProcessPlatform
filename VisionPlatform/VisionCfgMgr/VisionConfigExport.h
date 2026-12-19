/**
 * @file VisionConfigExport.h
 * @brief 声明配置管理模块导出宏 VISION_CONFIG_API，按是否编译本库选择导出或导入
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_CONFIG_EXPORT_H
#define VISION_CONFIG_EXPORT_H

#ifdef VISION_CONFIG_EXPORTS
#define VISION_CONFIG_API __declspec(dllexport)
#else
#define VISION_CONFIG_API __declspec(dllimport)
#endif

#endif
