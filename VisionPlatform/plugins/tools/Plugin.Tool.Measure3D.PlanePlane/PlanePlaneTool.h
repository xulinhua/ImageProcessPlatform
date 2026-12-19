/**
 * @file PlanePlaneTool.h
 * @brief 声明面面测量工具，计算两平面的距离与夹角
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_PlanePlane_TOOL_H
#define VISION_PlanePlane_TOOL_H
#include "ToolBase.h"
namespace Vision {
/** @brief 面面测量工具：计算两平面的距离与夹角 */
class PlanePlaneTool : public ToolBase {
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