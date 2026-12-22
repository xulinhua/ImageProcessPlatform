/**
 * @file AlgLibKind.cpp
 * @brief 实现算法库种类（与插件 algLib() 登记名对应；UI 列名用短标题）
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "AlgLibKind.h"
#include <cctype>

namespace Vision {

namespace {

// 小写拷贝，便于比较
std::string toLowerAscii(const std::string& s)
{
    std::string o = s;
    for (size_t i = 0; i < o.size(); ++i) {
        o[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(o[i])));
    }
    return o;
}

} // namespace

// UI 短标题
const char* algLibKindTitle(AlgLibKind k)
{
    switch (k) {
    case AlgLibKind::AlgLibHal:  return "Hal";
    case AlgLibKind::AlgLibHik:  return "Hik";
    case AlgLibKind::AlgLibHray: return "Hray";
    case AlgLibKind::AlgLibCv:   return "CV";
    case AlgLibKind::AlgLibPcl:  return "PCL";
    case AlgLibKind::AlgLibOpen3d: return "Open3D";
    case AlgLibKind::AlgLibOnnx: return "Onnx";
    default:          return "";
    }
}

// 插件登记名
const char* algLibKindRegName(AlgLibKind k)
{
    switch (k) {
    case AlgLibKind::AlgLibHal:  return "halcon";
    case AlgLibKind::AlgLibHik:  return "hik";
    case AlgLibKind::AlgLibHray: return "hray";
    case AlgLibKind::AlgLibCv:   return "opencv";
    case AlgLibKind::AlgLibPcl:  return "pcl";
    case AlgLibKind::AlgLibOpen3d: return "open3d";
    case AlgLibKind::AlgLibOnnx: return "onnx";
    default:          return "";
    }
}

// 登记名 → 枚举
bool algLibKindFromRegName(const std::string& regName, AlgLibKind* out)
{
    if (!out || regName.empty()) {
        return false;
    }
    const std::string s = toLowerAscii(regName);
    if (s == "halcon" || s == "hal") {
        *out = AlgLibKind::AlgLibHal;
        return true;
    }
    if (s == "hik" || s == "hikvision") {
        *out = AlgLibKind::AlgLibHik;
        return true;
    }
    if (s == "hray" || s == "huary") {
        *out = AlgLibKind::AlgLibHray;
        return true;
    }
    if (s == "opencv" || s == "cv" || s == "open_cv") {
        *out = AlgLibKind::AlgLibCv;
        return true;
    }
    if (s == "pcl") {
        *out = AlgLibKind::AlgLibPcl;
        return true;
    }
    if (s == "open3d" || s == "open3D") {
        *out = AlgLibKind::AlgLibOpen3d;
        return true;
    }
    if (s == "onnx" || s == "onnxruntime") {
        *out = AlgLibKind::AlgLibOnnx;
        return true;
    }
    return false;
}

// 合法种类
bool algLibKindValid(int k)
{
    return k >= 0 && k < static_cast<int>(AlgLibKind::AlgLibKindMax);
}

}