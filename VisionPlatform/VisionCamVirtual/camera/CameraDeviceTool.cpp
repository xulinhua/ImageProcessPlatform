/**
 * @file CameraDeviceTool.cpp
 * @brief 实现相机采集。真相机 SDK 以后走 IGrabber；现绑定文件源设备仍可出图
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "CameraDeviceTool.h"
#include "VirtualCamFileSource.h"
#include "Translate.h"

namespace Vision {

namespace {

std::string paramStr(const ParamMap& p, const char* key)
{
    return p.value(key).toString();
}

} // namespace

ParamMap CameraDeviceTool::defaultParams() const
{
    ParamMap p;
    p.insert("acquire", std::string("trigger"));
    p.insert("exposureUs", 10000);
    p.insert("gain", 0.0);
    return p;
}

// 从绑定的文件源相机设备抓一帧写入工具输出
ToolOut CameraDeviceTool::execute(ToolContext& ctx)
{
    ToolOut out;
    if (!ctx.sol || !ctx.tool) {
        out.message = std::string(Translate::tr("上下文无效"));
        return out;
    }
    HardwareDevice* dev = ctx.sol->findDevice(ctx.tool->deviceId);
    if (!dev) {
        out.message = std::string(Translate::tr("未绑定采集设备。请在工具参数里选择设备。"));
        return out;
    }
    if (dev->kind != DeviceKind::DeviceCamera) {
        out.message = std::string(Translate::tr("绑定设备不是相机。"));
        return out;
    }
    std::string err;
    const int64_t fid = ctx.frameSeq ? ++(*ctx.frameSeq) : 1;
    if (dev->cameraBackend != CameraBackend::CameraBackendFile) {
        out.message = std::string(Translate::tr("相机 SDK 未接入。请把该工具改绑文件源设备，或使用「图像文件/文件夹」。"));
        return out;
    }
    std::string path = paramStr(dev->defaultParams, "folder");
    if (path.empty()) {
        path = paramStr(dev->defaultParams, "path");
    }
    if (path.empty()) {
        path = paramStr(ctx.tool->params, "path");
    }
    const std::string sourceMode = "folder";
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
