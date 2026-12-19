/**
 * @file ToolParaFitSphere.hpp
 * @brief Open3D 算法库中球面拟合的参数类型，保存距离阈值 distance，默认 0.5
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_TOOLPARAFITSPHERE_H
#define VISION_TOOLPARAFITSPHERE_H
#include "ToolParaBase.h"
#include <HsCommData/HsError.h>
#include <string>
namespace Vision {
/** @brief Open3D 算法库中球面拟合运行参数的键名：距离阈值 distance */
struct FitSphereKey {
    static constexpr const char* distance = "distance";
};
/** @brief Open3D 算法库的球面拟合参数对象，从 ToolParam 的 run 段读出距离阈值 */
class ToolParaFitSphere : public ToolParaBase {
public:
    static const char* typeId() { return "ToolParaFitSphere"; }
    const char* typeName() const override { return typeId(); }
    /** @brief Open3D 算法库中球面拟合的运行参数：距离阈值 distance，默认 0.5 */
    struct Run {
        double distance;
        Run() : distance(0.5) {}
    };
    Run run;
    int loadCode() const { return loadCode_; }
    void load(const ToolParam& src) override {
        loadCode_ = HS_OK;
        const ParamMap& runMap = src.run;
        run.distance = runMap.value(FitSphereKey::distance).toDouble(0.5);
        judge = src.judge;
    }
private:
    int loadCode_ = HS_OK;
};
}
#endif
