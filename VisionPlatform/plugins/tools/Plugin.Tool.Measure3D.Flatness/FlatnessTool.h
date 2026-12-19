/**
 * @file FlatnessTool.h
 * @brief 声明平面度工具，计算点云相对平面的峰谷与 RMS
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_Flatness_TOOL_H
#define VISION_Flatness_TOOL_H
#include "ToolBase.h"
namespace Vision {
/** @brief 平面度工具：计算点云相对平面的平面度（峰谷与 RMS） */
class FlatnessTool : public ToolBase {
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