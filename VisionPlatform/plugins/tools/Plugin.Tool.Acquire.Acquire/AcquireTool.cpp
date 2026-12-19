/**
 * @file AcquireTool.cpp
 * @brief 采集工具：经 CameraLibMgr 或虚拟源取图并写输出图像
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "AcquireTool.h"
#include "CameraLibMgr.h"
#include "VirtualCamFileSource.h"
#include "TextEncoding.h"
#include "VisionVersion.h"
#include <vector>

namespace {
// 当前版本。必须等于变更表最后一行
const char kToolVersion[] = "1.0.0.0";
// 变更表。只追加，不删旧行
const Vision::VerNoteRaw kVerNotes[] = {
    { "1.0.0.0", "首版" },
};

// 注册名
const char kToolName[] = "camera.acquire";
// 界面显示名
const char kDisplayName[] = "采集";
// 工具说明
const char kDescription[] = "从已配置的相机、文件夹或图像模块取图";

// 按换行拆开记录的图像路径
std::vector<std::string> splitLines(const std::string& packed)
{
    std::vector<std::string> out;
    std::string cur;
    for (size_t i = 0; i < packed.size(); ++i) {
        const char c = packed[i];
        if (c == '\n' || c == '\r') {
            if (!cur.empty()) {
                out.push_back(cur);
                cur.clear();
            }
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) {
        out.push_back(cur);
    }
    return out;
}
}

// 注册名
std::string Vision::AcquireTool::toolName() const
{
    return kToolName;
}

// 工具大类
Vision::ToolType Vision::AcquireTool::type() const
{
    return Vision::ToolType::Acquire;
}

// 界面显示名
std::string Vision::AcquireTool::displayName() const
{
    return kDisplayName;
}

// 工具版本
std::string Vision::AcquireTool::version() const
{
    return std::string(kToolVersion);
}

// 版本变更，只追加
std::vector<Vision::VerNote> Vision::AcquireTool::versionNotes() const
{
    return Vision::verNotesFrom(kVerNotes, static_cast<int>(sizeof(kVerNotes) / sizeof(kVerNotes[0])));
}


// 工具说明
std::string Vision::AcquireTool::description() const
{
    return kDescription;
}

// 参数说明
std::vector<Vision::ParamField> Vision::AcquireTool::paramFields() const
{
    std::vector<Vision::ParamField> f;
    f.push_back(Vision::paramDevice("deviceId", "采集模块"));
    f.push_back(Vision::paramDouble("exposureUs", "曝光(us)", 0.0, true, 0.0, false, 0.0));
    f.push_back(Vision::paramDouble("gain", "增益", 0.0, false, 0.0, false, 0.0));
    f.push_back(Vision::paramString("triggerMode", "触发模式", std::string("Continuous"),
                                    Vision::paramChoices("Continuous", "Software", "Hardware")));
    f.push_back(Vision::paramString("triggerSource", "触发源", std::string("Line1"), std::vector<std::string>()));
    return f;
}

// 按文件、图像列表或文件夹取图
Vision::ToolOut Vision::AcquireTool::execute(const Vision::ToolIn& in)
{
        Vision::ToolOut out;
        Vision::ParamMap runtime = in.runtime;
        const int64_t fid = static_cast<int64_t>(runtime.value("frameId").toDouble(1));
        const std::string mode = in.param.run.value("sourceMode").toString();
        std::string err;
        // 单文件模式：每次读同一路径
        if (mode == "file") {
            const HsCommData::HsImage fb = Vision::VirtualCamFileSource::grab(in.param.run.value("path").toString(), "file", &runtime, fid, &err);
            out.runtime = runtime;
            if (fb.isNull()) {
                out.message = err;
                return out;
            }
            out.ok = true;
            out.image = fb;
            out.frameId = fb.frameId;
            out.message = runtime.value("lastFile").toString();
            return out;
        }
        // 其余按绑定设备状态分流，状态由 Job 执行前写入
        const std::string st = in.param.run.value("deviceStatus").toString();
        if (st == "missing" || st.empty()) {
            out.message = "未绑定采集模块";
            return out;
        }
        if (st == "not_acquire" || st == "not_camera") {
            out.message = "绑定的不是采集模块";
            return out;
        }
        if (st == "no_sdk") {
            out.message = "相机 SDK 未接入或未配置厂商";
            return out;
        }
        if (st == "sdk") {
            Vision::ParamMap params;
            params.insert("vendor", in.param.run.value("vendor").toString());
            params.insert("serialNumber", in.param.run.value("serialNumber").toString());
            if (params.value("serialNumber").toString().empty()) {
                params.insert("serialNumber", in.param.run.value("serial").toString());
            }
            Vision::CameraLibMgr& mgr = Vision::CameraLibMgr::instance();
            if (!mgr.openCamera(params, &err)) {
                out.message = err.empty() ? "打开相机失败" : err;
                return out;
            }
            const std::string vendor = params.value("vendor").toString();
            const std::string serial = params.value("serialNumber").toString();

            const double exposureUs = in.param.run.value("exposureUs").toDouble(0.0);
            if (exposureUs > 0.0) {
                if (!mgr.setExposure(vendor, serial, exposureUs, &err)) {
                    out.message = err.empty() ? "设置曝光失败" : err;
                    return out;
                }
            }
            // 参数中显式包含 gain 时才写入（含合法的 0）；兼容旧键 gainDb
            double gainVal = 0.0;
            bool hasGain = false;
            if (in.param.run.contains("gain") && !in.param.run.value("gain").isNull()) {
                gainVal = in.param.run.value("gain").toDouble(0.0);
                hasGain = true;
            } else if (in.param.run.contains("gainDb") && !in.param.run.value("gainDb").isNull()) {
                gainVal = in.param.run.value("gainDb").toDouble(0.0);
                hasGain = true;
            }
            if (hasGain) {
                if (!mgr.setGain(vendor, serial, gainVal, &err)) {
                    out.message = err.empty() ? "设置增益失败" : err;
                    return out;
                }
            }

            std::string modeSym = in.param.run.value("triggerMode").toString();
            if (modeSym.empty()) {
                modeSym = "Continuous";
            }
            Vision::CameraTriggerMode mode = Vision::CameraTriggerMode::Continuous;
            if (modeSym == "Software") {
                mode = Vision::CameraTriggerMode::Software;
            } else if (modeSym == "Hardware") {
                mode = Vision::CameraTriggerMode::Hardware;
            }
            const std::string src = in.param.run.value("triggerSource").toString();
            if (!src.empty() && mode == Vision::CameraTriggerMode::Hardware) {
                mgr.setTriggerSource(vendor, serial, src, &err);
            }
            if (!mgr.setTriggerMode(vendor, serial, mode, &err)) {
                out.message = err.empty() ? "设置触发模式失败" : err;
                return out;
            }
            if (!mgr.startGrabbing(vendor, serial, &err)) {
                out.message = err.empty() ? "开始取流失败" : err;
                return out;
            }
            if (mode == Vision::CameraTriggerMode::Software) {
                mgr.executeSoftwareTrigger(vendor, serial, &err);
            }
            const HsCommData::HsImage fb = mgr.grab(params, fid, 5000, &err);
            out.runtime = runtime;
            if (fb.isNull()) {
                out.message = err.empty() ? "采图失败" : err;
                return out;
            }
            out.ok = true;
            out.image = fb;
            out.frameId = fb.frameId;
            out.message = vendor + ":" + serial;
            return out;
        }
        // 图像模块：按 runtime 里的 index 轮流取记录的图
        if (st == "image") {
            const std::vector<std::string> files = splitLines(in.param.run.value("images").toString());
            if (files.empty()) {
                out.message = "图像模块没有记录图像路径";
                return out;
            }
            int idx = static_cast<int>(runtime.value("index").toDouble(0));
            if (idx < 0 || idx >= static_cast<int>(files.size())) {
                idx = 0;
            }
            const HsCommData::HsImage fb = Vision::VirtualCamFileSource::grab(files[static_cast<size_t>(idx)], "file", &runtime, fid, &err);
            out.runtime = runtime;
            if (fb.isNull()) {
                out.message = err.empty() ? "没有可用图像" : err;
                return out;
            }
            out.runtime.insert("index", static_cast<double>((idx + 1) % static_cast<int>(files.size())));
            out.ok = true;
            out.image = fb;
            out.frameId = fb.frameId;
            out.message = runtime.value("lastFile").toString();
            return out;
        }
        // 其他情况按文件夹顺序取图
        const HsCommData::HsImage fb = Vision::VirtualCamFileSource::grab(in.param.run.value("path").toString(), "folder", &runtime, fid, &err);
        out.runtime = runtime;
        if (fb.isNull()) {
            out.message = err.empty() ? "没有可用图像" : err;
            return out;
        }
        out.ok = true;
        out.image = fb;
        out.frameId = fb.frameId;
        out.message = runtime.value("lastFile").toString();
        return out;
    }

// 克隆本实例
Vision::ToolBase* Vision::AcquireTool::clone() const
{
    AcquireTool* p = new AcquireTool();
    p->copyInstanceDataFrom(*this);
    return p;
}

// 返回本工具参数对象

const Vision::ToolParaBase* Vision::AcquireTool::toolParam() const
{
    return &m_param;
}
