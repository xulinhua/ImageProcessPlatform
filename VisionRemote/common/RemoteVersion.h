/**
 * @file RemoteVersion.h
 * @brief 远程控制软件版本。四个程序共用这一处，不在各处再写版本字符串
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_REMOTE_COMMON_REMOTE_VERSION_H_
#define VISION_REMOTE_COMMON_REMOTE_VERSION_H_

/** @brief 主版本。不兼容的安装布局或产品行为变更时加一 */
#define REMOTE_VERSION_MAJOR 1
/** @brief 次版本。兼容的功能增加时加一 */
#define REMOTE_VERSION_MINOR 0
/** @brief 修订号。缺陷修复时加一 */
#define REMOTE_VERSION_PATCH 0
/** @brief 日志和界面使用的版本字符串，格式为主版本.次版本.修订号 */
#define REMOTE_VERSION_STRING "1.0.0"

#endif  // VISION_REMOTE_COMMON_REMOTE_VERSION_H_
