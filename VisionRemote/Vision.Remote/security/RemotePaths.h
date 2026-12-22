/**
 * @file RemotePaths.h
 * @brief exe 同级「exe名」目录布局：config / log / image / video（无 Qt，两端共用）
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_REMOTE_PATHS_H
#define VISION_REMOTE_PATHS_H

#include <string>

namespace Vision {

/**
 * @class RemotePaths
 * @brief 用 GetModuleFileName 定位路径：exe旁\\RemoteMaster\\config 等，与 VP 目录隔离
 */
class RemotePaths {
public:
    /** @brief exe 所在目录（无尾斜杠） */
    static std::wstring exeDirW();
    /** @brief exe 文件名（无扩展名），如 RemoteMaster / RemoteClient */
    static std::wstring exeStemW();
    /** @brief exe旁\\exe名，数据根目录 */
    static std::wstring dataRootW();
    /** @brief 数据根\\config */
    static std::wstring configDirW();
    /** @brief 数据根\\log */
    static std::wstring logDirW();
    /** @brief 数据根\\image */
    static std::wstring imageDirW();
    /** @brief 数据根\\video */
    static std::wstring videoDirW();

    /** @brief config\\name */
    static std::wstring configFileW(const wchar_t* name);
    /** @brief log\\name */
    static std::wstring logFileW(const wchar_t* name);

    /** @brief 宽路径转 UTF-8 */
    static std::string narrow(const std::wstring& path);
    /** @brief UTF-8 转宽路径 */
    static std::wstring widen(const char* utf8);

    /**
     * @brief 创建数据根与四类目录，并把旧位置迁到新位置（目标已存在则跳过）
     * @note 可重复调用；大体积旧运行日志不自动搬
     */
    static void ensureLayout();

    /**
     * @brief 把当前目录和 DLL 搜索目录切到 exe 所在目录
     * @note 管理员右键启动时工作目录常是 System32，Qt 插件按当前目录查找会失败
     */
    static void fixWorkingDirectory();

private:
    /** @brief 当前模块完整路径。取不到时返回 "." */
    static std::wstring modulePath();
    /** @brief 当前模块所在目录，无尾斜杠 */
    static std::wstring moduleDir();
    /** @brief 当前模块文件名，去掉扩展名 */
    static std::wstring moduleStem();
    /** @brief 目录不存在时创建。已存在则不动 */
    static void makeDir(const std::wstring& dir);
    /** @brief 路径是已存在的文件 */
    static bool fileExists(const std::wstring& path);
    /** @brief 路径是已存在的目录 */
    static bool dirExists(const std::wstring& path);
    /** @brief 源文件存在且目标不存在时移动；移动失败则复制 */
    static void moveIfAbsent(const std::wstring& from, const std::wstring& to);
    /** @brief 把源目录里的文件迁到目标目录，目标已有同名文件则跳过 */
    static void moveDirFilesIfAbsent(const std::wstring& fromDir, const std::wstring& toDir);
    /** @brief 旧的 %LOCALAPPDATA%\Vision.Remote 目录。取不到时为空 */
    static std::wstring localAppVision();
    /** @brief %APPDATA% 下指定应用目录。取不到时为空 */
    static std::wstring roamingApp(const wchar_t* app);
};

}

#endif
