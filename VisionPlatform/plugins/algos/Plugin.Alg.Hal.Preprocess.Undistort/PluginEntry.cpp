/**
 * @file PluginEntry.cpp
 * @brief Plugin.Alg.Hal.Preprocess.Undistort 插件入口：查询接口版本并注册本插件
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "PluginEntry.h"
#include "HalUndistort.h"

VISION_PLUGIN_EXPORT int VisionPlugin_apiVersion()
{
    return 1;
}

// register halcon undistort
VISION_PLUGIN_EXPORT void VisionPlugin_register(Vision::IPluginHost* host)
{
    if (host) {
        host->addAlg(new Vision::HalUndistort());
    }
}
