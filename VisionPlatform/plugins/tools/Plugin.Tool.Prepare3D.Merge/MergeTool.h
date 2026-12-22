/**
 * @file MergeTool.h
 * @brief 点云合并工具壳。把多路输入点云拼成一路输出
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_PLUGINS_TOOLS_PLUGIN_TOOL_PREPARE3D_MERGE_MERGETOOL_H_
#define VISION_PLUGINS_TOOLS_PLUGIN_TOOL_PREPARE3D_MERGE_MERGETOOL_H_

#include "ToolBase.h"

namespace Vision {

/**
 * @class MergeTool
 * @brief 合并多路输入点云。空点云跳过，全部为空时执行失败
 */
class MergeTool : public ToolBase {
public:
    /** @brief 注册名 prepare3d.merge */
    std::string toolName() const override;
    /** @brief 所属大类 Prepare3D */
    ToolType type() const override;
    /** @brief 界面显示名 */
    std::string displayName() const override;
    /** @brief 工具版本 */
    std::string version() const override;
    /** @brief 版本变更记录 */
    std::vector<VerNote> versionNotes() const override;
    /** @brief 工具说明 */
    std::string description() const override;
    /** @brief 缺省参数。本工具没有可调参数 */
    ParamMap defaultParams() const override;
    /** @brief 参数说明。本工具没有表单 */
    std::vector<ParamField> paramFields() const override;
    /** @brief 两路点云输入和一路点云输出 */
    std::vector<PortDesc> ports() const override;
    /** @brief 按输入点云合并并写出结果 */
    ToolOut execute(const ToolIn& in) override;
    /** @brief 复制本工具实例 */
    ToolBase* clone() const override;
};

}  // namespace Vision

#endif  // VISION_PLUGINS_TOOLS_PLUGIN_TOOL_PREPARE3D_MERGE_MERGETOOL_H_
