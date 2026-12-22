/**
 * @file Perm.cpp
 * @brief 实现权限表的一页：页面名 + 该页下的控件权限列表
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "Perm.h"

namespace Vision {

// 第 i 条权限；越界返回 PermNone
Perm permissionAt(int i)
{
    static const Perm k[] = {
        Perm::PermRuntimeView,
        Perm::PermRuntimeStartStop,
        Perm::PermRuntimeResetCount,
        Perm::PermRuntimeSwitchSolution,
        Perm::PermEnterDesign,
        Perm::PermEditSolution,
        Perm::PermEditDevice,
        Perm::PermRunJobDebug,
        Perm::PermManageUsers,
        Perm::PermEditAppSettings,
        Perm::PermViewLogs,
        Perm::PermManageLogs,
        Perm::PermEditComm
    };
    if (i < 0 || i >= 13) {
        return Perm::PermNone;
    }
    return k[i];
}

// 点分权限标识（与位枚举对照）
const char* permissionId(Perm p)
{
    switch (p) {
    case Perm::PermRuntimeView:           return "runtime.view";
    case Perm::PermRuntimeStartStop:      return "runtime.start_stop";
    case Perm::PermRuntimeResetCount:     return "runtime.reset_count";
    case Perm::PermRuntimeSwitchSolution: return "runtime.switch_solution";
    case Perm::PermEnterDesign:           return "design.enter";
    case Perm::PermEditSolution:          return "design.edit_solution";
    case Perm::PermEditDevice:            return "device.edit";
    case Perm::PermEditComm:              return "comm.edit";
    case Perm::PermRunJobDebug:           return "design.run_debug";
    case Perm::PermManageUsers:           return "user.manage";
    case Perm::PermEditAppSettings:       return "app.settings";
    case Perm::PermViewLogs:              return "log.view";
    case Perm::PermManageLogs:            return "log.manage";
    default:                        return "";
    }
}

// 标识 → 位；未知返回 PermNone
Perm permissionFromId(const char* id)
{
    if (!id || !*id) {
        return Perm::PermNone;
    }
    for (int i = 0; i < permissionCount(); ++i) {
        const Perm p = permissionAt(i);
        if (std::string(permissionId(p)) == id) {
            return p;
        }
    }
    return Perm::PermNone;
}

// 权限中文标题（设置表左侧）
std::string permissionTitle(Perm p)
{
    switch (p) {
    case Perm::PermRuntimeView:           return Translate::tr("查看运行界面");
    case Perm::PermRuntimeStartStop:      return Translate::tr("开始 / 停止");
    case Perm::PermRuntimeResetCount:     return Translate::tr("清零产量");
    case Perm::PermRuntimeSwitchSolution: return Translate::tr("运行态切换方案");
    case Perm::PermEnterDesign:           return Translate::tr("进入设计态");
    case Perm::PermEditSolution:          return Translate::tr("编辑方案 / 工站 / 流程");
    case Perm::PermEditDevice:            return Translate::tr("设备管理");
    case Perm::PermEditComm:              return Translate::tr("通信管理");
    case Perm::PermRunJobDebug:           return Translate::tr("调试运行本工具 / 流程");
    case Perm::PermManageUsers:           return Translate::tr("用户管理");
    case Perm::PermEditAppSettings:       return Translate::tr("系统设置、控件权限");
    case Perm::PermViewLogs:              return Translate::tr("查看日志");
    case Perm::PermManageLogs:            return Translate::tr("日志管理");
    default:                        return "";
    }
}

// 权限说明（设置表提示）
std::string permissionHint(Perm p)
{
    switch (p) {
    case Perm::PermRuntimeView:           return Translate::tr("运行页图像、统计、结果历史");
    case Perm::PermRuntimeStartStop:      return Translate::tr("左侧开始、停止按钮与菜单");
    case Perm::PermRuntimeResetCount:     return Translate::tr("清零按钮与菜单");
    case Perm::PermRuntimeSwitchSolution: return Translate::tr("运行页「切换方案」");
    case Perm::PermEnterDesign:           return Translate::tr("顶栏切到设计；无权限时弹登录提权");
    case Perm::PermEditSolution:          return Translate::tr("改工站、流程、工具、ROI");
    case Perm::PermEditDevice:            return Translate::tr("设备台账与连接参数");
    case Perm::PermEditComm:              return Translate::tr("串口 / TCP / UDP / MODBUS 通道");
    case Perm::PermRunJobDebug:           return Translate::tr("设计态「运行本工具 / 本流程」");
    case Perm::PermManageUsers:           return Translate::tr("增减用户、改角色、重置口令");
    case Perm::PermEditAppSettings:       return Translate::tr("开机自动登录、角色权限表");
    case Perm::PermViewLogs:              return Translate::tr("打开日志管控，查看操作与调试记录");
    case Perm::PermManageLogs:            return Translate::tr("按日删除操作日志、调试日志文件");
    default:                        return "";
    }
}

std::string permPageNodeId(int page)
{
    switch (page) {
    case 0: return "page|runtime";
    case 1: return "page|design";
    case 2: return "page|device";
    case 3: return "page|system";
    case 4: return "page|log";
    default: return std::string();
    }
}

std::string permNodeId(Perm p)
{
    switch (p) {
    case Perm::PermRuntimeView:           return "page|runtime|view";
    case Perm::PermRuntimeStartStop:      return "page|runtime|start_stop";
    case Perm::PermRuntimeResetCount:     return "page|runtime|reset_count";
    case Perm::PermRuntimeSwitchSolution: return "page|runtime|switch_solution";
    case Perm::PermEnterDesign:           return "page|design|enter";
    case Perm::PermEditSolution:          return "page|design|edit_solution";
    case Perm::PermRunJobDebug:           return "page|design|run_debug";
    case Perm::PermEditDevice:            return "page|device|edit";
    case Perm::PermEditComm:              return "page|device|comm";
    case Perm::PermManageUsers:           return "page|system|users";
    case Perm::PermEditAppSettings:       return "page|system|settings";
    case Perm::PermViewLogs:              return "page|log|view";
    case Perm::PermManageLogs:            return "page|log|manage";
    default:                        return std::string();
    }
}

bool permDefaultOn(UserRole role, Perm p)
{
    if (role == UserRole::RoleFactory || p == Perm::PermRuntimeView || p == Perm::PermRuntimeStartStop) {
        return true;
    }
    if (role == UserRole::RoleOperator) {
        return false;
    }
    if (p == Perm::PermManageUsers || p == Perm::PermEditAppSettings || p == Perm::PermManageLogs) {
        return role == UserRole::RoleAdmin;
    }
    return true;
}

bool permNodeLocked(UserRole role, Perm p)
{
    if (p == Perm::PermRuntimeView) {
        return true;
    }
    if (role != UserRole::RoleAdmin) {
        return false;
    }
    return p == Perm::PermManageUsers || p == Perm::PermEditAppSettings || p == Perm::PermViewLogs || p == Perm::PermManageLogs;
}

// 角色出厂权限掩码。只给旧的角色表读取，界面判断走权限树
uint32_t defaultPerms(UserRole role)
{
    if (role == UserRole::RoleFactory) {
        uint32_t all = 0;
        for (int i = 0; i < permissionCount(); ++i) {
            all |= static_cast<uint32_t>(permissionAt(i));
        }
        return all;
    }
    uint32_t p = static_cast<uint32_t>(Perm::PermRuntimeView | Perm::PermRuntimeStartStop);
    if (role == UserRole::RoleOperator) {
        return p;
    }
    p |= static_cast<uint32_t>(Perm::PermRuntimeResetCount | Perm::PermRuntimeSwitchSolution | Perm::PermEnterDesign
         | Perm::PermEditSolution | Perm::PermEditDevice | Perm::PermEditComm | Perm::PermRunJobDebug | Perm::PermViewLogs);
    if (role == UserRole::RoleAdmin) {
        p |= static_cast<uint32_t>(Perm::PermManageUsers | Perm::PermEditAppSettings | Perm::PermManageLogs);
    }
    return p;
}

// 角色锁定位：不能在设置里关掉
uint32_t lockedPerms(UserRole role)
{
    if (role == UserRole::RoleFactory) {
        return defaultPerms(UserRole::RoleFactory);
    }
    uint32_t p = static_cast<uint32_t>(Perm::PermRuntimeView);
    if (role == UserRole::RoleAdmin) {
        p |= static_cast<uint32_t>(Perm::PermManageUsers | Perm::PermEditAppSettings | Perm::PermViewLogs | Perm::PermManageLogs);
    }
    return p;
}

// 结合操作员两项开关后的有效掩码
uint32_t permissionsForRole(UserRole role, bool operatorReset, bool operatorSwitch)
{
    if (role == UserRole::RoleFactory) {
        return defaultPerms(UserRole::RoleFactory);
    }
    uint32_t p = defaultPerms(role);
    if (role == UserRole::RoleOperator) {
        if (operatorReset) {
            p |= static_cast<uint32_t>(Perm::PermRuntimeResetCount);
        }
        if (operatorSwitch) {
            p |= static_cast<uint32_t>(Perm::PermRuntimeSwitchSolution);
        }
    }
    return p;
}

// 第 page 个权限页面；越界返回空页
PermPageDesc permPageAt(int page)
{
    static const Perm kRuntime[] = {
        Perm::PermRuntimeView, Perm::PermRuntimeStartStop, Perm::PermRuntimeResetCount, Perm::PermRuntimeSwitchSolution
    };
    static const Perm kDesign[] = {
        Perm::PermEnterDesign, Perm::PermEditSolution, Perm::PermRunJobDebug
    };
    static const Perm kDevice[] = {
        Perm::PermEditDevice, Perm::PermEditComm
    };
    static const Perm kSystem[] = {
        Perm::PermManageUsers, Perm::PermEditAppSettings
    };
    static const Perm kLog[] = {
        Perm::PermViewLogs, Perm::PermManageLogs
    };
    PermPageDesc d;
    d.title = "";
    d.hint = "";
    d.items = 0;
    d.itemCount = 0;
    if (page == 0) {
        d.title = Translate::tr("运行页");
        d.hint = Translate::tr("运行态画面与按钮");
        d.items = kRuntime;
        d.itemCount = 4;
    } else if (page == 1) {
        d.title = Translate::tr("设计页");
        d.hint = Translate::tr("配方编辑与调试运行");
        d.items = kDesign;
        d.itemCount = 3;
    } else if (page == 2) {
        d.title = Translate::tr("设备页");
        d.hint = Translate::tr("设备台账");
        d.items = kDevice;
        d.itemCount = 2;
    } else if (page == 3) {
        d.title = Translate::tr("系统页");
        d.hint = Translate::tr("用户与本机设置");
        d.items = kSystem;
        d.itemCount = 2;
    } else if (page == 4) {
        d.title = Translate::tr("日志页");
        d.hint = Translate::tr("操作日志与调试日志");
        d.items = kLog;
        d.itemCount = 2;
    }
    return d;
}

// 旧设置没有日志位时，给工程师、管理员补上出厂日志权限
void migrateLogPermBits(uint32_t* op, uint32_t* eng, uint32_t* admin)
{
    if (!op || !eng || !admin) {
        return;
    }
    const uint32_t logBits = static_cast<uint32_t>(Perm::PermViewLogs) | static_cast<uint32_t>(Perm::PermManageLogs);
    if (((*op | *eng | *admin) & logBits) == 0) {
        *eng |= static_cast<uint32_t>(Perm::PermViewLogs);
        *admin |= logBits;
    }
}

// 角色中文名
std::string roleTitle(UserRole role)
{
    switch (role) {
    case UserRole::RoleAdmin:    return Translate::tr("管理员");
    case UserRole::RoleEngineer: return Translate::tr("工程师");
    case UserRole::RoleOperator: return Translate::tr("操作员");
    case UserRole::RoleFactory:  return Translate::tr("厂家");
    default:           return Translate::tr("操作员");
    }
}

}
