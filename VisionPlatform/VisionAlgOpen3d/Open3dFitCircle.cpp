/**
 * @file Open3dFitCircle.cpp
 * @brief 实现 RANSAC 拟合空间圆（Open3D）
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "Open3dFitCircle.h"
#include "VisionVersion.h"
#include <HsCommData/HsError.h>
#include <HsCommData/HsTuple.h>
#include <cmath>
#include <cstdio>
#if defined(VISION_HAS_OPEN3D)
#include <open3d/geometry/PointCloud.h>

#endif
namespace Vision {
namespace {
const VerNoteRaw kVerNotes[] = { { "1.0.0.0", "measure3d.fit_circle pipeline" } };
}
std::vector<VerNote> Open3dFitCircle::version_notes() const { return verNotesFrom(kVerNotes, 1); }
// 仅初始化 shot_err_，圆心半径在 alg_run 中计算
Open3dFitCircle::Open3dFitCircle() : shot_err_(0) {}
// 空实现，成员按默认析构回收
Open3dFitCircle::~Open3dFitCircle() {}
int Open3dFitCircle::tool_reset() { tol_.reset(); result_=AlgToolOut(); shot_err_=0; shot_msg_.clear(); cloud_=HsCommData::Cloud3(); cloud2_=HsCommData::Cloud3(); return HS_OK; }
int Open3dFitCircle::proc_input(const AlgToolIn& in) {
#if !defined(VISION_HAS_OPEN3D)
    shot_err_ = HS_ERR_OPERATOR; shot_msg_ = "未安装 Open3d"; return shot_err_;
#else
    ToolParaFitCircle local; const ToolParaFitCircle* p = paraOf(in, &local); para_ = *p;
    if (!in.clouds.empty() && !in.clouds[0].cloud.isEmpty()) cloud_ = in.clouds[0].cloud;
    if (in.clouds.size() >= 2 && !in.clouds[1].cloud.isEmpty()) cloud2_ = in.clouds[1].cloud;
    for (size_t i = 0; i < in.clouds.size(); ++i) {
        if (in.clouds[i].port == "template" || in.clouds[i].port == "target" || in.clouds[i].port == "ref") cloud2_ = in.clouds[i].cloud;
    }
    return HS_OK;
#endif
}
int Open3dFitCircle::alg_run(const AlgToolIn& in) {
    (void)in;
#if !defined(VISION_HAS_OPEN3D)
    shot_err_ = HS_ERR_OPERATOR; shot_msg_ = "未安装 Open3d"; return shot_err_;
#else
    if (cloud_.xyz.size() < 3) { shot_err_ = HS_ERR_OPERATOR; shot_msg_ = "点太少或退化"; return shot_err_; }
    open3d::geometry::PointCloud pc = ops_.to_cloud(cloud_);
    auto plane = pc.SegmentPlane(para_.run.distance, 3, 1000); Eigen::Vector4d model = std::get<0>(plane);
    Eigen::Vector3d mean(0,0,0); for (auto&p:cloud_.xyz) mean+=Eigen::Vector3d(p.x,p.y,p.z); mean/=double(cloud_.xyz.size());
    double r=0; for (auto&p:cloud_.xyz) r+=(Eigen::Vector3d(p.x,p.y,p.z)-mean).norm(); r/=double(cloud_.xyz.size());
    result_.ok=true; result_.errCode=HS_OK;
    result_.values.insert("cx",mean.x()); result_.values.insert("cy",mean.y()); result_.values.insert("cz",mean.z());
    result_.values.insert("r",r); result_.values.insert("nx",model(0)); result_.values.insert("ny",model(1)); result_.values.insert("nz",model(2));
    return HS_OK;
#endif
}
int Open3dFitCircle::judge_tol(const AlgToolIn& in) {
    tol_.reset();
    const std::vector<std::string> keys = result_.values.keys();
    for (size_t i = 0; i < keys.size(); ++i) {
        const ParamValue v = result_.values.value(keys[i]);
        if (v.kind() == ParamValue::Kind::KindInt) tol_.put_int(keys[i], v.toInt(0));
        else if (v.kind() == ParamValue::Kind::KindDouble) tol_.put(keys[i], v.toDouble(0));
    }
    tol_.judge(para_.judge.empty() ? in.judge : para_.judge, nullptr);
    return HS_OK;
}
int Open3dFitCircle::alg_rst_proc(const AlgToolIn&, AlgToolOut* out) {
    result_.errCode = shot_err_;
    if (shot_err_ != HS_OK) { result_.ok=false; result_.runOk=false; if(!shot_msg_.empty()) result_.message=shot_msg_; }
    else { result_.runOk=true; if(!result_.ok && result_.errCode==HS_OK) result_.ok = tol_.ok; if(result_.ok) result_.ok = tol_.ok; tol_.apply(&result_); }
    *out = result_; return shot_err_;
}
// 拟合圆：先 SegmentPlane 得平面法向，再以质心与平均半径输出圆心
int Open3dFitCircle::execute(const AlgToolIn& in, AlgToolOut* out) {
    if (!out) return HS_ERR_NULL;
    run_timer_.start(); tool_reset(); run_timer_.mark("tool_reset");
    int step = proc_input(in); run_timer_.mark("proc_input");
    if (step == HS_OK) { step = alg_run(in); run_timer_.mark("alg_run"); }
    if (step == HS_OK) { step = judge_tol(in); run_timer_.mark("judge_tol"); }
    alg_rst_proc(in, out); run_timer_.stop("alg_rst_proc");
    write_alg_steps(out, run_timer_.sections(), run_timer_.totalMs());
    return step != HS_OK ? step : shot_err_;
}
}
