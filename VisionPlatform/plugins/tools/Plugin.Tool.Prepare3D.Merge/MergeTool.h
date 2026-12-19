/**
 * @file MergeTool.h
 * @brief 声明点云合并工具，合并多路输入点云
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_Merge_TOOL_H
#define VISION_Merge_TOOL_H
#include "ToolBase.h"
namespace Vision {
/** @brief 点云合并工具：合并多路输入点云 */
class MergeTool : public ToolBase {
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