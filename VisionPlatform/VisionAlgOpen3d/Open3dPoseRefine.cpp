/**
 * @file Open3dPoseRefine.cpp
 * @brief Open3dPoseRefine 实现
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "Open3dPoseRefine.h"
#include "VisionVersion.h"
#include <HsCommData/HsError.h>
#include <HsCommData/HsTuple.h>
#include <cmath>
#include <cstdio>
#if defined(VISION_HAS_OPEN3D)
#include <open3d/geometry/PointCloud.h>
#include <open3d/pipelines/registration/Registration.h>

#endif
namespace Vision {
namespace {
const VerNoteRaw kVerNotes[] = { { "1.0.0.0", "locate3d.pose_refine pipeline" } };
}
std::vector<VerNote> Open3dPoseRefine::version_notes() const { return verNotesFrom(kVerNotes, 1); }
// 置错误码为 0，精修用源/目标云稍后由输入提供
Open3dPoseRefine::Open3dPoseRefine() : shot_err_(0) {}
// 无额外资源释放
Open3dPoseRefine::~Open3dPoseRefine() {}
int Open3dPoseRefine::tool_reset() { tol_.reset(); result_=AlgToolOut(); shot_err_=0; shot_msg_.clear(); cloud_=HsCommData::Cloud3(); cloud2_=HsCommData::Cloud3(); return HS_OK; }
int Open3dPoseRefine::proc_input(const AlgToolIn& in) {
#if !defined(VISION_HAS_OPEN3D)
    shot_err_ = HS_ERR_OPERATOR; shot_msg_ = "未安装 Open3d"; return shot_err_;
#else
    ToolParaPoseRefine local; const ToolParaPoseRefine* p = paraOf(in, &local); para_ = *p;
    if (!in.clouds.empty() && !in.clouds[0].cloud.isEmpty()) cloud_ = in.clouds[0].cloud;
    if (in.clouds.size() >= 2 && !in.clouds[1].cloud.isEmpty()) cloud2_ = in.clouds[1].cloud;
    for (size_t i = 0; i < in.clouds.size(); ++i) {
        if (in.clouds[i].port == "template" || in.clouds[i].port == "target" || in.clouds[i].port == "ref") cloud2_ = in.clouds[i].cloud;
    }
    return HS_OK;
#endif
}
int Open3dPoseRefine::alg_run(const AlgToolIn& in) {
    (void)in;
#if !defined(VISION_HAS_OPEN3D)
    shot_err_ = HS_ERR_OPERATOR; shot_msg_ = "未安装 Open3d"; return shot_err_;
#else
    if (cloud_.isEmpty() || cloud2_.isEmpty()) { shot_err_ = HS_ERR_OPERATOR; shot_msg_ = "缺少点云"; return shot_err_; }
    open3d::geometry::PointCloud source = ops_.to_cloud(cloud_);
    open3d::geometry::PointCloud target = ops_.to_cloud(cloud2_);
    open3d::pipelines::registration::ICPConvergenceCriteria crit; crit.max_iteration_ = para_.run.maxIter;
    auto result = open3d::pipelines::registration::RegistrationICP(source, target, para_.run.maxCorr, Eigen::Matrix4d::Identity(),
        open3d::pipelines::registration::TransformationEstimationPointToPoint(), crit);
    HsCommData::Pose3 pose = ops_.matrix_to_pose(result.transformation_);
    result_.ok=true; result_.errCode=HS_OK;
    result_.values.insert("tx", pose.tx); result_.values.insert("ty", pose.ty); result_.values.insert("tz", pose.tz);
    result_.values.insert("fitness", result.inlier_rmse_);
    PortPose3 pp; pp.pose = pose; result_.poses3.push_back(pp);
    return HS_OK;
#endif
}
int Open3dPoseRefine::judge_tol(const AlgToolIn& in) {
    tol_.reset();
    const std::vector<std::string> keys = result_.values.keys();
    for (size_t i = 0; i < keys.size(); ++i) {
        const ParamValue v = result_.values.value(keys[i]);
        if (v.kind() == ParamValue::Kind::KindInt) tol_.put_int(keys[i], v.toInt(0));
        else if (v.kind() == ParamValue::Kind::KindDouble) tol_.put(keys[i], v.toDouble(0));
    }
    if (result_.values.contains("fitness")) {
        const double fitness = result_.values.value("fitness").toDouble(0.0);
        if (fitness > para_.run.minFitness) {
            tol_.ok = false;
            tol_.add_miss("fitness", fitness, 0.0, para_.run.minFitness);
        }
    }
    tol_.judge(para_.judge.empty() ? in.judge : para_.judge, nullptr);
    return HS_OK;
}
int Open3dPoseRefine::alg_rst_proc(const AlgToolIn&, AlgToolOut* out) {
    result_.errCode = shot_err_;
    if (shot_err_ != HS_OK) { result_.ok=false; result_.runOk=false; if(!shot_msg_.empty()) result_.message=shot_msg_; }
    else { result_.runOk=true; if(!result_.ok && result_.errCode==HS_OK) result_.ok = tol_.ok; if(result_.ok) result_.ok = tol_.ok; tol_.apply(&result_); }
    *out = result_; return shot_err_;
}
// 位姿精修：双点云点对点 ICP，写出变换与 fitness 后做公差判定
int Open3dPoseRefine::execute(const AlgToolIn& in, AlgToolOut* out) {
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
