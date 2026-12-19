/**
 * @file DepthFileTool.h
 * @brief 从磁盘加载深度图工具（acquire3d.depth_file），保持 16 位灰度
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_DepthFile_TOOL_H
#define VISION_DepthFile_TOOL_H
#include "ToolBase.h"
namespace Vision {
/** @brief 按 UTF-8 路径加载 PNG/TIFF 等深度图；PixelUInt16 不压成 8 位 */
class DepthFileTool : public ToolBase {
public:
    /** @brief 注册名 acquire3d.depth_file */
    std::string toolName() const;
    /** @brief 归类为三维/深度采集工具 */
    ToolType type() const;
    /** @brief 界面显示名 */
    std::string displayName() const;
    /** @brief 工具版本号 */
    std::string version() const;
    /** @brief 版本变更说明（只追加） */
    std::vector<VerNote> versionNotes() const;
    /** @brief 一句话说明本工具用途 */
    std::string description() const;
    /** @brief 默认参数（含空路径等） */
    ParamMap defaultParams() const;
    /** @brief 参数字段元数据（路径等） */
    std::vector<ParamField> paramFields() const;
    /** @brief 输出端口：深度图图像 */
    std::vector<PortDesc> ports() const;
    /** @brief 读文件并产出 HsImage；失败写入 ToolOut.message */
    ToolOut execute(const ToolIn& in);
    /** @brief 本 DLL 内 new 克隆 */
    ToolBase* clone() const;
};
}
#endif