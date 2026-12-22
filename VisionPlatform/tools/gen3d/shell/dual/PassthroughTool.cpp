/**
 * @file PassthroughTool.cpp
 * @brief 按轴范围直通滤波（Open3D） 的工具壳
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "PassthroughTool.h"
#include "AlgToolBase.h"
#include "VisionVersion.h"
#include <HsCommData/HsError.h>

namespace Vision {
namespace {
const VerNoteRaw kVerNotes[] = { { "1.0.0.0", "直通滤波" } };
}
std::string PassthroughTool::toolName() const { return "prepare3d.passthrough"; }
ToolType PassthroughTool::type() const { return ToolType::Prepare3D; }
std::string PassthroughTool::displayName() const { return "直通滤波"; }
std::string PassthroughTool::version() const { return "1.0.0.0"; }
std::vector<VerNote> PassthroughTool::versionNotes() const { return verNotesFrom(kVerNotes, 1); }
std::string PassthroughTool::description() const { return "直通滤波工具"; }
std::vector<ParamField> PassthroughTool::paramFields() const
{
    std::vector<ParamField> f;
    f.push_back(paramString("axis", "轴", std::string("z"), paramChoices("x", "y", "z")));
    f.push_back(paramDouble("min", "最小", -1e6, true, 0.0, false, 0.0));
    f.push_back(paramDouble("max", "最大", 1e6, true, 0.0, false, 0.0));
    return f;
}
ParamMap PassthroughTool::defaultParams() const { return defaultsFrom(paramFields()); }
std::vector<PortDesc> PassthroughTool::ports() const
{
    std::vector<PortDesc> p;
    p.push_back(PortDesc(PortDir::In, PortData::Cloud)); p.push_back(PortDesc(PortDir::Out, PortData::Cloud));
    return p;
}
// 执行
ToolOut PassthroughTool::execute(const ToolIn& in)
{
    ToolIn shot = in;
    if (shot.algLib != AlgLibPcl && shot.algLib != AlgLibOpen3d) { shot.algLib = AlgLibPcl; }
    ToolOut out = runAlgToolBase(toolName(), shot, false);
    if (out.errCode == HS_ERR_NO_ALG) { out.message = "未登记点云算法"; }
    return out;
}
// 克隆
ToolBase* PassthroughTool::clone() const
{
    PassthroughTool* p = new PassthroughTool();
    p->copyInstanceDataFrom(*this);
    return p;
}
}
