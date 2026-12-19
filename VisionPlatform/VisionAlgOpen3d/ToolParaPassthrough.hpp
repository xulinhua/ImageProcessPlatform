/**
 * @file ToolParaPassthrough.hpp
 * @brief Open3D 算法库中直通滤波的参数类型，保存过滤轴 axis 以及范围下限 min、上限 max
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_TOOLPARAPASSTHROUGH_H
#define VISION_TOOLPARAPASSTHROUGH_H
#include "ToolParaBase.h"
#include <HsCommData/HsError.h>
#include <string>
namespace Vision {
/** @brief Open3D 算法库中直通滤波运行参数的键名：过滤轴 axis，范围下限 min，范围上限 max */
struct PassthroughKey {
    static constexpr const char* axis = "axis";
    static constexpr const char* min = "min";
    static constexpr const char* max = "max";
};
/** @brief Open3D 算法库的直通滤波参数对象，从 ToolParam 的 run 段读出过滤轴和范围上下限 */
class ToolParaPassthrough : public ToolParaBase {
public:
    static const char* typeId() { return "ToolParaPassthrough"; }
    const char* typeName() const override { return typeId(); }
    /** @brief Open3D 算法库中直通滤波的运行参数：过滤轴 axis 默认 z，范围下限 min 默认 -1e9，范围上限 max 默认 1e9 */
    struct Run {
        std::string axis;
        double min;
        double max;
        Run() : axis("z"), min(-1e9), max(1e9) {}
    };
    Run run;
    int loadCode() const { return loadCode_; }
    void load(const ToolParam& src) override {
        loadCode_ = HS_OK;
        const ParamMap& runMap = src.run;
        run.axis = runMap.value(PassthroughKey::axis).toString();
        if (run.axis.empty()) run.axis = "z";
        run.min = runMap.value(PassthroughKey::min).toDouble(-1e9);
        run.max = runMap.value(PassthroughKey::max).toDouble(1e9);
        judge = src.judge;
    }
private:
    int loadCode_ = HS_OK;
};
}
#endif
