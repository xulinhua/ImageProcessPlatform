/**
 * @file TransformTool.h
 * @brief 声明坐标变换工具，用位姿或参数对点云做刚体变换
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_Transform_TOOL_H
#define VISION_Transform_TOOL_H
#include "ToolBase.h"
namespace Vision {
/** @brief 坐标变换工具：用位姿或参数对点云做刚体变换 */
class TransformTool : public ToolBase {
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