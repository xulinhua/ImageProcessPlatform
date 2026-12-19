/**
 * @file ToolParaFitLine.hpp
 * @brief Open3D 算法库中直线拟合的参数类型，保存距离阈值 distance，默认 0.5
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_TOOLPARAFITLINE_H
#define VISION_TOOLPARAFITLINE_H
#include "ToolParaBase.h"
#include <HsCommData/HsError.h>
#include <string>
namespace Vision {
/** @brief Open3D 算法库中直线拟合运行参数的键名：距离阈值 distance */
struct FitLineKey {
    static constexpr const char* distance = "distance";
};
/** @brief Open3D 算法库的直线拟合参数对象，从 ToolParam 的 run 段读出距离阈值 */
class ToolParaFitLine : public ToolParaBase {
public:
    static const char* typeId() { return "ToolParaFitLine"; }
    const char* typeName() const override { return typeId(); }
    /** @brief Open3D 算法库中直线拟合的运行参数：距离阈值 distance，默认 0.5 */
    struct Run {
        double distance;
        Run() : distance(0.5) {}
    };
    Run run;
    int loadCode() const { return loadCode_; }
    void load(const ToolParam& src) override {
        loadCode_ = HS_OK;
        const ParamMap& runMap = src.run;
        run.distance = runMap.value(FitLineKey::distance).toDouble(0.5);
        judge = src.judge;
    }
private:
    int loadCode_ = HS_OK;
};
}
#endif
