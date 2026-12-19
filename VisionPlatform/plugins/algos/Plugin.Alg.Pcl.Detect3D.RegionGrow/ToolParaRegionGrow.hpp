/**
 * @file ToolParaRegionGrow.hpp
 * @brief PCL 插件中区域生长分割的参数类型，保存平滑度 smoothness 和最小区域点数 minSize
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_TOOLPARAREGIONGROW_H
#define VISION_TOOLPARAREGIONGROW_H
#include "ToolParaBase.h"
#include <HsCommData/HsError.h>
#include <string>
namespace Vision {
/** @brief PCL 区域生长分割的运行参数键名：smoothness 和 minSize */
struct RegionGrowKey {
    static constexpr const char* smoothness = "smoothness";
    static constexpr const char* minSize = "minSize";
};
/** @brief PCL 区域生长分割算法的参数对象，load 时从 ToolParam 读出运行参数和判定参数 */
class ToolParaRegionGrow : public ToolParaBase {
public:
    static const char* typeId() { return "ToolParaRegionGrow"; }
    const char* typeName() const override { return typeId(); }
    /** @brief PCL 区域生长分割的运行参数：平滑度 smoothness，最小区域点数 minSize */
    struct Run {
        double smoothness;
        int minSize;
        Run() : smoothness(3.0), minSize(50) {}
    };
    Run run;
    int loadCode() const { return loadCode_; }
    void load(const ToolParam& src) override {
        loadCode_ = HS_OK;
        const ParamMap& runMap = src.run;
        run.smoothness = runMap.value(RegionGrowKey::smoothness).toDouble(3.0);
        run.minSize = runMap.value(RegionGrowKey::minSize).toInt(50);
        judge = src.judge;
    }
private:
    int loadCode_ = HS_OK;
};
}
#endif
