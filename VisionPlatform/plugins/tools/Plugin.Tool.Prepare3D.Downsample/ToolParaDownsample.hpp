/**
 * @file ToolParaDownsample.hpp
 * @brief 工具中点云降采样的参数类型，保存体素边长 leaf，默认 1.0
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_TOOLPARADOWNSAMPLE_H
#define VISION_TOOLPARADOWNSAMPLE_H
#include "ToolParaBase.h"
#include <HsCommData/HsError.h>
#include <string>
namespace Vision {
/** @brief 降采样工具中运行参数的键名：体素边长 leaf */
struct DownsampleKey {
    static constexpr const char* leaf = "leaf";
};
/** @brief 降采样工具的参数对象，从 ToolParam 的 run 段读出体素边长 */
class ToolParaDownsample : public ToolParaBase {
public:
    static const char* typeId() { return "ToolParaDownsample"; }
    const char* typeName() const override { return typeId(); }
    /** @brief 降采样工具的运行参数：体素边长 leaf 默认 1.0 */
    struct Run {
        double leaf;
        Run() : leaf(1.0) {}
    };
    Run run;
    int loadCode() const { return loadCode_; }
    void load(const ToolParam& src) override {
        loadCode_ = HS_OK;
        const ParamMap& runMap = src.run;
        run.leaf = runMap.value(DownsampleKey::leaf).toDouble(1.0);
        judge = src.judge;
    }
private:
    int loadCode_ = HS_OK;
};
}
#endif
