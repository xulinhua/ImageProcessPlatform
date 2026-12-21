/**
 * @file CameraTypes.h
 * @brief 相机枚举结果与公共错误/触发/事件类型（均为 enum class，禁止隐式转 int）
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_CAMERA_TYPES_H
#define VISION_CAMERA_TYPES_H

#include "ParamValue.h"
#include <string>

namespace Vision {

/** @brief 一枚厂商插件枚举到的相机 */
struct CameraDeviceInfo {
    std::string vendorId;   ///< 厂商键：huaray / hikvision / basler
    std::string key;        ///< 稳定键，通常 vendorId:serial
    std::string title;      ///< 界面标题
    std::string model;      ///< 型号
    std::string serial;     ///< 序列号
    ParamMap params;        ///< 建议默认打开参数
};

/**
 * @brief 采集触发模式
 * Continuous：TriggerMode=Off 连续出图
 * Software：TriggerMode=On + TriggerSource=Software
 * Hardware：TriggerMode=On + 线触发源（Line0/Line1/...）
 */
enum class CameraTriggerMode {
    Continuous = 0,
    Software = 1,
    Hardware = 2
};

/**
 * @brief 统一错误码（映射各厂商 SDK 错误）
 * Unsupported：该厂商/机型无此能力，接口仍存在
 */
enum class CameraErrorCode {
    Ok = 0,
    NotOpen = 1,
    Timeout = 2,
    Disconnected = 3,
    AccessDenied = 4,
    InvalidParameter = 5,
    Unsupported = 6,
    Busy = 7,
    Internal = 8
};

/** @brief 设备事件码（断线等）；跨 DLL 的 C 回调仍传 int，内部显式转换 */
enum class CameraEventCode {
    Disconnected = 1,
    Reconnected = 2,
    Error = 3
};

}

#endif
