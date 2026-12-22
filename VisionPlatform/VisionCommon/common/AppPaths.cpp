/**
 * @file AppPaths.cpp
 * @brief 实现本机目录约定：一律相对 exe，数据落在 exe/data（不跟系统 AppData）
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "AppPaths.h"
#include "TextEncoding.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>

namespace Vision {

static std::string g_exeDir;

// 拼接两段路径：前段为空时直接返回后段，前段已以分隔符结尾时不再补反斜杠
static std::string joinPath(const std::string& a, const std::string& b)
{
    if (a.empty()) {
        return b;
    }
    const char c = a[a.size() - 1];
    if (c == '\\' || c == '/') {
        return a + b;
    }
    return a + "\\" + b;
}

// 创建单个目录，目录已存在或创建失败时不报错
static void mkdirOne(const std::string& p)
{
    CreateDirectoryW(utf8ToWide(p).c_str(), 0);
}

// 记下 exe 所在目录，之后 exeDir 直接返回它
void AppPaths::setExeDir(const std::string& dir)
{
    g_exeDir = dir;
}

// 返回已设置的 exe 目录；未设置则取当前模块路径并截出所在目录，取不到时返回 "."
std::string AppPaths::exeDir()
{
    if (!g_exeDir.empty()) {
        return g_exeDir;
    }
    wchar_t buf[MAX_PATH];
    const DWORD n = GetModuleFileNameW(0, buf, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) {
        return std::string(".");
    }
    const std::string s = wideToUtf8(buf);
    const size_t slash = s.find_last_of("\\/");
    if (slash == std::string::npos) {
        return std::string(".");
    }
    return s.substr(0, slash);
}

// 数据根固定为 exe\data（内部相对的 logs/solutions 等位置不变）
std::string AppPaths::rootDir()
{
    return joinPath(exeDir(), "data");
}

// 与 rootDir 相同
std::string AppPaths::dataDir()
{
    return rootDir();
}

// 日志目录：数据根下的 logs
std::string AppPaths::logsDir()
{
    return joinPath(rootDir(), "logs");
}

// 方案目录：数据根下的 solutions
std::string AppPaths::solutionsDir()
{
    return joinPath(rootDir(), "solutions");
}

std::string AppPaths::compositesDir()
{
    return joinPath(rootDir(), "composites");
}

// 本机设置 JSON 路径
std::string AppPaths::settingsFile()
{
    return joinPath(rootDir(), "settings.json");
}

// 旧的单一库，只在迁移时打开
std::string AppPaths::legacyDatabaseFile()
{
    return joinPath(rootDir(), "vision.db");
}

// 权限库：data\auth.db
std::string AppPaths::authFile()
{
    return joinPath(rootDir(), "auth.db");
}

// 日志库：data\log.db
std::string AppPaths::logFile()
{
    return joinPath(rootDir(), "log.db");
}

// 生产库：data\prod.db
std::string AppPaths::prodFile()
{
    return joinPath(rootDir(), "prod.db");
}

// 验证复核库：data\verify.db
std::string AppPaths::verifyFile()
{
    return joinPath(rootDir(), "verify.db");
}

// 标定记录库：data\calib.db
std::string AppPaths::calibFile()
{
    return joinPath(rootDir(), "calib.db");
}

// 标定追溯文件目录
std::string AppPaths::calibDir()
{
    return joinPath(rootDir(), "calib");
}

// 插件根目录：exe\plugins
std::string AppPaths::pluginsDir()
{
    return joinPath(exeDir(), "plugins");
}

// 工具插件目录
std::string AppPaths::pluginsToolsDir()
{
    return joinPath(pluginsDir(), "tools");
}

// 算法插件目录
std::string AppPaths::pluginsAlgosDir()
{
    return joinPath(pluginsDir(), "algos");
}

// 创建数据根及其下的标定、日志、方案、组合目录，以及插件根和工具、算法插件目录
void AppPaths::ensureDirs()
{
    mkdirOne(rootDir());
    mkdirOne(calibDir());
    mkdirOne(logsDir());
    mkdirOne(solutionsDir());
    mkdirOne(compositesDir());
    mkdirOne(pluginsDir());
    mkdirOne(pluginsToolsDir());
    mkdirOne(pluginsAlgosDir());
}

std::string AppPaths::pluginsCamerasDir()
{
    return joinPath(pluginsDir(), "cameras");
}
}
