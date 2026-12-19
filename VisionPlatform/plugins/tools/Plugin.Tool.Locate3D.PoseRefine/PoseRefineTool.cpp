/**
 * @file PoseRefineTool.cpp
 * @brief 以初值做 ICP 精修
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "PoseRefineTool.h"
#include "VisionVersion.h"
#include <HsCommData/HsError.h>
#include <HsCommData/HsException.h>
#include <cstdio>
#include <vector>

namespace {
const char kToolVersion[] = "1.0.0.0";
const Vision::VerNoteRaw kVerNotes[] = { { "1.0.0.0", "以初值做 ICP 精修" } };
const char kToolName[] = "locate3d.pose_refine";
const char kDisplayName[] = "位姿精修";
const char kDescription[] = "以初值做 ICP 精修";
Vision::ParamMap defaultsFromFields(const std::vector<Vision::ParamField>& fields)
{
    Vision::ParamMap m;
    for (size_t i = 0; i < fields.size(); ++i) {
        if (fields[i].type == Vision::ParamFieldType::Device) continue;
        m.insert(fields[i].key, fields[i].def);
    }
    return m;
}
}

Vision::PoseRefineTool::PoseRefineTool() {}
Vision::PoseRefineTool::~PoseRefineTool() {}
Vision::ToolBase* Vision::PoseRefineTool::clone() const
{
    PoseRefineTool* p = new PoseRefineTool();
    p->copyInstanceDataFrom(*this);
    return p;
}
std::string Vision::PoseRefineTool::tool_name() const { return kToolName; }
Vision::ToolType Vision::PoseRefineTool::type() const { return Vision::ToolType::Locate3D; }
std::string Vision::PoseRefineTool::display_name() const { return kDisplayName; }
std::string Vision::PoseRefineTool::description() const { return kDescription; }
std::string Vision::PoseRefineTool::version() const { return std::string(kToolVersion); }
std::vector<Vision::VerNote> Vision::PoseRefineTool::version_notes() const
{ return Vision::verNotesFrom(kVerNotes, 1); }
Vision::ParamMap Vision::PoseRefineTool::default_params() const { return defaultsFromFields(cfg_param()); }
std::vector<Vision::ParamField> Vision::PoseRefineTool::cfg_param() const
{
    std::vector<Vision::ParamField> f;
    f.push_back(Vision::paramDouble("maxCorr","最大对应距离",5.0,true,0.0,false,0.0));
    f.push_back(Vision::paramInt("maxIter","最大迭代",50,true,1,true,500));
    f.push_back(Vision::paramDouble("minFitness","fitness上限",1.0e9,true,0.0,false,0.0));
    return f;
}
const Vision::ToolParaBase* Vision::PoseRefineTool::tool_param() const { return &param_; }
int Vision::PoseRefineTool::check_param(std::string* detail) const
{
    if (param_.loadCode() != HS_OK) {
        if (detail) *detail = HsCommData::HsException(param_.loadCode()).errorMessage();
        return param_.loadCode();
    }
    return HS_OK;
}
Vision::OutputSpec Vision::PoseRefineTool::cfg_output() const
{
    Vision::OutputSpec spec; Vision::OutputField f; f.key = "fitness"; f.title = "fitness";
    spec.fields.push_back(f); return spec;
}
Vision::TolSpec Vision::PoseRefineTool::cfg_tol() const
{
    Vision::TolSpec spec; Vision::TolField f; f.key = "fitness"; f.title = "fitness";
    f.defMin = 0; f.defMax = 10; spec.items.push_back(f); return spec;
}
Vision::DisplaySpec Vision::PoseRefineTool::cfg_display() const { return Vision::DisplaySpec(); }
Vision::ToolCaps Vision::PoseRefineTool::cfg_roi() const { return Vision::ToolCaps(); }
std::vector<Vision::PortDesc> Vision::PoseRefineTool::ports() const
{
    std::vector<PortDesc> p;
    p.push_back(PortDesc(PortDir::In, PortData::Cloud));
    PortDesc tmpl(PortDir::In, PortData::Cloud); tmpl.slot.name = "template"; p.push_back(tmpl);
    p.push_back(PortDesc(PortDir::Out, PortData::Pose3));
    p.push_back(PortDesc(PortDir::Out, PortData::Cloud));
    p.push_back(PortDesc(PortDir::Out, PortData::Tuple));
    p.push_back(PortDesc(PortDir::Out, PortData::Logic));
    return p;
}
int Vision::PoseRefineTool::execute(const Vision::ToolIn& in, Vision::ToolOut* out) { return shot(in, out); }
void Vision::PoseRefineTool::log_result(Vision::ToolOut* out) const
{
    if (!out) return;
    Vision::ToolTrace trace; trace.action = "result";
    trace.detail = out->message.empty() ? (out->ok ? "ok" : "fail") : out->message;
    out->traces.push_back(trace);
}
void Vision::PoseRefineTool::fill_alg_in(const Vision::ToolIn& in, Vision::AlgToolIn* ain) const
{
    ain->mode = in.mode;
    ain->clouds = in.inputIo.clouds;
    ain->poses3 = in.inputIo.poses3;
    ain->shapes3 = in.inputIo.shapes3;
    ain->images = in.inputIo.images;
    if (!in.inputIo.images.empty()) {
        ain->imagePtr = &in.inputIo.images[0].image;
        ain->imageNative = in.inputIo.images[0].native;
    } else {
        ain->imagePtr = &in.input;
        ain->imageNative = in.inputNative;
    }
    ain->param = &param_;
    ain->run = in.param.run;
    ain->teach = in.param.learn;
    ain->judge = in.param.judge;
    ain->solutionDir = in.solutionDir;
    ain->toolDataDir = in.toolDataDir;
}
int Vision::PoseRefineTool::shot(const Vision::ToolIn& in, Vision::ToolOut* out)
{
    if (!out) return HS_ERR_NULL;
    *out = Vision::ToolOut();
    Vision::ToolIn shotIn = in;
    if (shotIn.algLib != Vision::AlgLibKind::AlgLibPcl && shotIn.algLib != Vision::AlgLibKind::AlgLibOpen3d) shotIn.algLib = Vision::AlgLibKind::AlgLibPcl;
    attachAlg(shotIn.toolDataDir);
    param_.load(shotIn.param);
    if (param_.loadCode() != HS_OK) {
        out->ok = false; out->errCode = param_.loadCode();
        out->message = HsCommData::HsException(param_.loadCode()).errorMessage();
        return out->errCode;
    }
    Vision::AlgToolBase* alg = attachedAlg();
    if (!alg) { out->ok = false; out->errCode = HS_ERR_NO_ALG; out->message = "未登记点云算法"; return out->errCode; }
    Vision::AlgToolIn ain; fill_alg_in(shotIn, &ain);
    Vision::AlgToolOut algOut; alg->shot_init(ain, &algOut);
    const int code = alg->run(Vision::ExecMode::Auto, ain, &algOut);
    if (code != HS_OK && algOut.errCode == HS_OK) { algOut.errCode = code; algOut.ok = false; }
    out->ok = algOut.ok; out->errCode = algOut.errCode; out->error = algOut.errCode != HS_OK;
    out->message = algOut.message; out->values = algOut.values;
    out->io.clouds = algOut.clouds; out->io.poses3 = algOut.poses3; out->io.shapes3 = algOut.shapes3;
    out->io.tuples = algOut.tuples; out->io.images = algOut.images;
    if (!algOut.image.image.isNull()) out->image = algOut.image.image;
    out->traces = algOut.traces; out->syncIo(); log_result(out);
    return out->errCode;
}
Vision::ToolOut Vision::PoseRefineTool::execute(const Vision::ToolIn& in)
{
    Vision::ToolOut out; execute(in, &out); return out;
}