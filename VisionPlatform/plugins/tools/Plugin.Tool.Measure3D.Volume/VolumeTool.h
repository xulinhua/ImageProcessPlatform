/**
 * @file VolumeTool.h
 * @brief 声明体积工具，按柱体近似计算基准面以上的体积
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_Volume_TOOL_H
#define VISION_Volume_TOOL_H
#include "ToolBase.h"
namespace Vision {
/** @brief 体积工具：按柱体近似计算基准面以上的体积 */
class VolumeTool : public ToolBase {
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