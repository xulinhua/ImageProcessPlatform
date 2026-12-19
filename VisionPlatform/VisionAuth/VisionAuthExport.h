/**
 * @file VisionAuthExport.h
 * @brief 声明认证模块导出宏 VISION_AUTH_API，按是否编译本库选择导出或导入
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_AUTH_EXPORT_H
#define VISION_AUTH_EXPORT_H

#ifdef VISION_AUTH_EXPORTS
#define VISION_AUTH_API __declspec(dllexport)
#else
#define VISION_AUTH_API __declspec(dllimport)
#endif

#endif
