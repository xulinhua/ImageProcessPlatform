/**
 * @file DepthFileTool.cpp
 * @brief 深度图文件采集工具：按路径加载深度图，保持 16 位灰
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "DepthFileTool.h"
#include "VisionVersion.h"
#include <HsCommData/HsError.h>
#include <HsCommData/HsImage.h>

namespace Vision {
namespace {
// 版本变更表，只追加
const VerNoteRaw kVerNotes[] = {
    { "1.0.0.0", "深度图文件" },
    { "1.0.1.0", "经 VirtualCamFileSource 加载（8 位）" },
    { "1.0.2.0", "改用 HsImage::load，PNG/TIFF 16 位灰保持 PixelUInt16" },
};
}

// 注册名
std::string DepthFileTool::toolName() const { return "acquire3d.depth_file"; }
// 工具大类
ToolType DepthFileTool::type() const { return ToolType::Acquire3D; }
// 界面显示名
std::string DepthFileTool::displayName() const { return "深度图文件"; }
// 工具版本
std::string DepthFileTool::version() const { return "1.0.2.0"; }
// 版本说明
std::vector<VerNote> DepthFileTool::versionNotes() const
{
    return verNotesFrom(kVerNotes, static_cast<int>(sizeof(kVerNotes) / sizeof(kVerNotes[0])));
}
// 工具说明
std::string DepthFileTool::description() const { return "从文件读取深度图（保持 16 位灰，不压成 8 位）"; }
// 参数字段
std::vector<ParamField> DepthFileTool::paramFields() const
{
    std::vector<ParamField> f;
    f.push_back(paramPath("path", "深度图路径", std::string()));
    return f;
}
// 默认参数
ParamMap DepthFileTool::defaultParams() const { return defaultsFrom(paramFields()); }
// 端口
std::vector<PortDesc> DepthFileTool::ports() const
{
    std::vector<PortDesc> p;
    p.push_back(PortDesc(PortDir::Out, PortData::Image));
    return p;
}

// 优先透传上游图；否则用 HsImage::load 读文件
ToolOut DepthFileTool::execute(const ToolIn& in)
{
    ToolOut out;
    if (!in.inputIo.images.empty() && !in.inputIo.images[0].image.isNull()) {
        out.io.images.push_back(in.inputIo.images[0]);
        out.ok = true;
        out.errCode = HS_OK;
        out.message = "使用上游深度图";
        return out;
    }
    const std::string path = in.param.run.value("path").toString();
    if (path.empty()) {
        out.error = true;
        out.errCode = HS_ERR_OPERATOR;
        out.message = "请指定深度图路径";
        return out;
    }
    const int64_t fid = static_cast<int64_t>(in.runtime.value("frameId").toDouble(1));
    const HsCommData::HsImage img = HsCommData::HsImage::load(path, fid);
    if (img.isNull()) {
        out.error = true;
        out.errCode = HS_ERR_OPERATOR;
        out.message = "深度图加载失败（需 PNG/TIFF/BMP/JPEG；16 位灰请用 PNG 或 TIFF）";
        return out;
    }
    PortImage ni;
    ni.port = "depth";
    ni.image = img;
    out.io.images.push_back(ni);
    out.image = img;
    out.frameId = img.frameId;
    out.ok = true;
    out.errCode = HS_OK;
    out.message = path;
    return out;
}

// 克隆实例
ToolBase* DepthFileTool::clone() const
{
    DepthFileTool* p = new DepthFileTool();
    p->copyInstanceDataFrom(*this);
    return p;
}
}
