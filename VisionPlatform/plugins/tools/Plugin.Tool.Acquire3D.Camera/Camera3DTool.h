/**
 * @file Camera3DTool.h
 * @brief 声明三维相机工具，从三维相机采集点云
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_Camera3D_TOOL_H
#define VISION_Camera3D_TOOL_H
#include "ToolBase.h"
namespace Vision {
/** @brief 三维相机工具：从三维相机采集点云 */
class Camera3DTool : public ToolBase {
public:
    std::string toolName() const;
    ToolType type() const;
    std::string displayName() const;
    std::string version() const;
    std::vector<VerNote> versionNotes() const;
    std::string description() const;
    ParamMap defaultParams() const;
    std::vector<ParamField> paramFields() const;
    std::vector<PortDesc> ports() const;
    ToolOut execute(const ToolIn& in);
    ToolBase* clone() const;
};
}
#endif