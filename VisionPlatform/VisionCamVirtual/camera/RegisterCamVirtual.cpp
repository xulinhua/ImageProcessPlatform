/**
 * @file RegisterCamVirtual.cpp
 * @brief 登记虚拟相机相关采集工具
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "CameraFileTool.h"
#include "CameraDeviceTool.h"
#include "ToolRegistry.h"

namespace Vision {

void registerCamVirtual()
{
    ToolRegistry::instance().add(new CameraDeviceTool());
    ToolRegistry::instance().add(new CameraFileTool());
}

}
