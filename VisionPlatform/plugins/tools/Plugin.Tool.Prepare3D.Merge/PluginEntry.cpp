/**
 * @file PluginEntry.cpp
 * @brief 点云合并工具插件入口。版本为 1，注册 MergeTool
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "PluginEntry.h"

#include "MergeTool.h"

// 插件接口版本
VISION_PLUGIN_EXPORT int VisionPlugin_apiVersion()
{
    return 1;
}

// 向宿主登记本工具
VISION_PLUGIN_EXPORT void VisionPlugin_register(Vision::IPluginHost* host)
{
    if (host) {
        host->addTool(new Vision::MergeTool());
    }
}
