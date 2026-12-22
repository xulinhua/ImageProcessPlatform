/**
 * @file PluginEntry.cpp
 * @brief 登记插件 Plugin.Alg.Open3d.Measure3D.FitCylinder 的算法或工具
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "PluginEntry.h"
#include "Open3dFitCylinder.h"
VISION_PLUGIN_EXPORT int VisionPlugin_apiVersion() { return 1; }
VISION_PLUGIN_EXPORT void VisionPlugin_register(Vision::IPluginHost* host)
{
    if (host) {
        host->addAlg(new Vision::Open3dFitCylinder());
    }
}
