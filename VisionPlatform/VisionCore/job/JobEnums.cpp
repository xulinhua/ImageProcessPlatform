/**
 * @file JobEnums.cpp
 * @brief 实现流程实例（JobCfg）触发方式
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "JobEnums.h"
#include "Translate.h"

namespace Vision {

// 执行方式
std::string execWayTitle(ExecWay way)
{
    switch (way) {
    case ExecWay::ExecCalled:     return Translate::tr("被调用");
    case ExecWay::ExecStopped:    return Translate::tr("停止");
    case ExecWay::ExecLoadOnce:   return Translate::tr("加载时一次");
    case ExecWay::ExecUnloadOnce: return Translate::tr("卸载时一次");
    case ExecWay::ExecActive:
    default:             return Translate::tr("主动执行");
    }
}

const char* execWayName(ExecWay way)
{
    switch (way) {
    case ExecWay::ExecCalled:     return "called";
    case ExecWay::ExecStopped:    return "stopped";
    case ExecWay::ExecLoadOnce:   return "loadOnce";
    case ExecWay::ExecUnloadOnce: return "unloadOnce";
    case ExecWay::ExecActive:
    default:             return "active";
    }
}

ExecWay execWayFromName(const std::string& name)
{
    if (name == "called") return ExecWay::ExecCalled;
    if (name == "stopped") return ExecWay::ExecStopped;
    if (name == "loadOnce") return ExecWay::ExecLoadOnce;
    if (name == "unloadOnce") return ExecWay::ExecUnloadOnce;
    return ExecWay::ExecActive;
}

ExecWay execWayFromLegacyTrigger(int trigger)
{
    if (trigger == 3) {
        return ExecWay::ExecActive;
    }
    if (trigger >= 0 && trigger <= 2) {
        return ExecWay::ExecCalled;
    }
    return ExecWay::ExecActive;
}

const char* failPolicyName(FailPolicy policy)
{
    switch (policy) {
    case FailPolicy::FailContinue: return "continue";
    case FailPolicy::FailStopAll:  return "stopAll";
    case FailPolicy::FailSkip:     return "skip";
    case FailPolicy::FailStopStation:
    default:           return "stopStation";
    }
}

FailPolicy failPolicyFromName(const std::string& name)
{
    if (name == "continue") return FailPolicy::FailContinue;
    if (name == "stopAll") return FailPolicy::FailStopAll;
    if (name == "skip") return FailPolicy::FailSkip;
    return FailPolicy::FailStopStation;
}

FailPolicy failPolicyFromLegacy(int value)
{
    if (value == 1) return FailPolicy::FailSkip;
    if (value == 2) return FailPolicy::FailContinue;
    return FailPolicy::FailStopStation;
}

GroupKind groupKindFromLegacy(int value)
{
    if (value == 1) return GroupKind::GroupParallel;
    if (value == 2) return GroupKind::GroupIf;
    if (value == 3) return GroupKind::GroupLoop;
    if (value == 0) return GroupKind::GroupSequence;
    return GroupKind::GroupKindUndefined;
}

const char* groupKindName(GroupKind kind)
{
    switch (kind) {
    case GroupKind::GroupIf:       return "if";
    case GroupKind::GroupLoop:     return "loop";
    case GroupKind::GroupParallel: return "parallel";
    case GroupKind::GroupSubJob:   return "subJob";
    case GroupKind::GroupSequence: return "sequence";
    default:            return "";
    }
}

GroupKind groupKindFromName(const std::string& name)
{
    if (name == "sequence") return GroupKind::GroupSequence;
    if (name == "if") return GroupKind::GroupIf;
    if (name == "loop") return GroupKind::GroupLoop;
    if (name == "parallel") return GroupKind::GroupParallel;
    if (name == "subJob") return GroupKind::GroupSubJob;
    return GroupKind::GroupKindUndefined;
}

// 失败策略显示名
std::string failPolicyTitle(FailPolicy p)
{
    switch (p) {
    case FailPolicy::FailContinue:    return Translate::tr("继续");
    case FailPolicy::FailStopStation: return Translate::tr("停工站");
    case FailPolicy::FailStopAll:     return Translate::tr("停全部");
    case FailPolicy::FailSkip:        return Translate::tr("跳过");
    default:              return Translate::tr("停工站");
    }
}
// 工具组语义显示名
std::string groupKindTitle(GroupKind k)
{
    switch (k) {
    case GroupKind::GroupSequence: return Translate::tr("顺序");
    case GroupKind::GroupIf:       return Translate::tr("条件");
    case GroupKind::GroupLoop:     return Translate::tr("循环");
    case GroupKind::GroupParallel: return Translate::tr("并行");
    case GroupKind::GroupSubJob:   return Translate::tr("子流程");
    default:            return Translate::tr("顺序");
    }
}

// 从整型解析组语义
GroupKind groupKindFromInt(int v)
{
    if (v < 0 || v >= static_cast<int>(GroupKind::GroupKindMax)) {
        return GroupKind::GroupKindUndefined;
    }
    return static_cast<GroupKind>(v);
}

// 结果规则三态显示名
std::string resultTermStateTitle(RstTermState s)
{
    switch (s) {
    case RstTermState::RstTermIgnore:    return Translate::tr("忽略");
    case RstTermState::RstTermRequireOk: return Translate::tr("要 OK");
    case RstTermState::RstTermRequireNg: return Translate::tr("要 NG");
    default:                  return Translate::tr("忽略");
    }
}

// 结果规则来源显示名
std::string resultTermKindTitle(RstTermKind k)
{
    switch (k) {
    case RstTermKind::RstTermTool: return Translate::tr("工具");
    case RstTermKind::RstTermRule: return Translate::tr("规则");
    default:             return Translate::tr("工具");
    }
}

}
