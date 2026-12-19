/**
 * @file ExtrinsicTool.h
 * @brief 声明多相机外参工具，由参数或位姿口输出外参位姿
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_Extrinsic_TOOL_H
#define VISION_Extrinsic_TOOL_H
#include "ToolBase.h"
namespace Vision {
/** @brief 多相机外参工具：由参数或位姿口输出外参位姿 */
class ExtrinsicTool : public ToolBase {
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