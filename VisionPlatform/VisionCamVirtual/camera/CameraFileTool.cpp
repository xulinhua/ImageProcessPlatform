/**
 * @file CameraFileTool.cpp
 * @brief CameraFileTool 实现
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "CameraFileTool.h"
#include "VirtualCamFileSource.h"

namespace Vision {

namespace {

std::string paramStr(const ParamMap& p, const char* key)
{
    return p.value(key).toString();
}

} // namespace

ParamMap CameraFileTool::defaultParams() const
{
    ParamMap p;
    p.insert("path", std::string());
    p.insert("sourceMode", std::string("folder"));
    p.insert("acquire", std::string("trigger"));
    p.insert("pixelFormat", std::string("mono8"));
    return p;
}

// 按工具/设备路径从文件或文件夹抓一帧图像
ToolOut CameraFileTool::execute(ToolContext& ctx)
{
    ToolOut out;
    if (!ctx.sol || !ctx.tool) {
        out.message = std::string(Translate::tr("上下文无效"));
        return out;
    }
    HardwareDevice* dev = ctx.sol->findDevice(ctx.tool->deviceId);
    std::string path = paramStr(ctx.tool->params, "path");
    std::string sourceMode = paramStr(ctx.tool->params, "sourceMode");
    if (sourceMode.empty()) {
        sourceMode = "folder";
    }
    if (path.empty() && dev) {
        path = paramStr(dev->defaultParams, "folder");
        if (path.empty()) {
            path = paramStr(dev->defaultParams, "path");
        }
    }
    std::string err;
    const int64_t fid = ctx.frameSeq ? ++(*ctx.frameSeq) : 1;
    const HsCommData::HsImage fb = VirtualCamFileSource::grab(path, sourceMode, &ctx.tool->runtime, fid, &err);
    if (fb.isNull()) {
        out.message = err;
        return out;
    }
    out.ok = true;
    out.image = fb;
    out.frameId = fb.frameId;
    out.message = ctx.tool->runtime.value("lastFile").toString();
    return out;
}

}
