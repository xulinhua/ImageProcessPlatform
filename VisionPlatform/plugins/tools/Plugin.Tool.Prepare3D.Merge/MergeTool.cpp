/**
 * @file MergeTool.cpp
 * @brief 点云合并：按输入顺序拼接非空点云
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "MergeTool.h"

#include <stdio.h>

#include <HsCommData/HsError.h>

#include "VisionVersion.h"

namespace Vision {

namespace {
const VerNoteRaw kVerNotes[] = { { "1.0.0.0", "点云合并" } };
}

// 注册名
std::string MergeTool::toolName() const
{
    return "prepare3d.merge";
}

// 所属大类
ToolType MergeTool::type() const
{
    return ToolType::Prepare3D;
}

// 界面显示名
std::string MergeTool::displayName() const
{
    return "点云合并";
}

// 工具版本
std::string MergeTool::version() const
{
    return "1.0.0.0";
}

// 版本变更记录
std::vector<VerNote> MergeTool::versionNotes() const
{
    return verNotesFrom(kVerNotes, 1);
}

// 工具说明
std::string MergeTool::description() const
{
    return "合并多路输入点云";
}

// 参数说明。本工具没有表单
std::vector<ParamField> MergeTool::paramFields() const
{
    return std::vector<ParamField>();
}

// 缺省参数。本工具没有可调参数
ParamMap MergeTool::defaultParams() const
{
    return ParamMap();
}
// 两路点云输入和一路点云输出
std::vector<PortDesc> MergeTool::ports() const
{
    std::vector<PortDesc> p;
    p.push_back(PortDesc(PortDir::In, PortData::Cloud));
    PortDesc extra(PortDir::In, PortData::Cloud);
    extra.slot.name = "cloud2";
    p.push_back(extra);
    p.push_back(PortDesc(PortDir::Out, PortData::Cloud));
    return p;
}
// 按输入顺序拼接非空点云
ToolOut MergeTool::execute(const ToolIn& in)
{
    ToolOut out;
    HsCommData::Cloud3 merged;
    for (size_t i = 0; i < in.inputIo.clouds.size(); ++i) {
        const HsCommData::Cloud3& c = in.inputIo.clouds[i].cloud;
        if (c.isEmpty()) {
            continue;
        }
        merged.xyz.insert(merged.xyz.end(), c.xyz.begin(), c.xyz.end());
        if (!c.normals.empty()) {
            if (merged.normals.empty()) {
                merged.normals.assign(merged.xyz.size() - c.xyz.size(), HsCommData::Point3d());
            }
            merged.normals.insert(merged.normals.end(), c.normals.begin(), c.normals.end());
        }
    }
    if (merged.xyz.empty()) {
        out.error = true;
        out.errCode = HS_ERR_OPERATOR;
        out.message = "没有点云";
        return out;
    }
    if (!merged.normals.empty() && merged.normals.size() != merged.xyz.size()) {
        merged.normals.clear();
    }
    PortCloud pc;
    pc.cloud = merged;
    out.io.clouds.push_back(pc);
    out.ok = true;
    out.errCode = HS_OK;
    char msg[64];
    sprintf_s(msg, "点数 %d", static_cast<int>(merged.xyz.size()));
    out.message = msg;
    return out;
}
// 复制本工具实例
ToolBase* MergeTool::clone() const
{
    MergeTool* p = new MergeTool();
    p->copyInstanceDataFrom(*this);
    return p;
}

}  // namespace Vision
