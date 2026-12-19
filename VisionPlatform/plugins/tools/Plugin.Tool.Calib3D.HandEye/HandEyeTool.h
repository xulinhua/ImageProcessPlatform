/**
 * @file HandEyeTool.h
 * @brief 声明手眼标定工具，由多组位姿求解手眼矩阵
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_HandEye_TOOL_H
#define VISION_HandEye_TOOL_H
#include "ToolBase.h"
namespace Vision {
/** @brief 手眼标定工具：由多组位姿求解手眼矩阵 */
class HandEyeTool : public ToolBase {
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