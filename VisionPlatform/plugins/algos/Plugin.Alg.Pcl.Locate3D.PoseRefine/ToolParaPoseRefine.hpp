/**
 * @file ToolParaPoseRefine.hpp
 * @brief PCL 插件中位姿精修的参数类型，保存最大对应距离、最大迭代次数和拟合度上限
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_TOOLPARAPOSEREFINE_H
#define VISION_TOOLPARAPOSEREFINE_H
#include "ToolParaBase.h"
#include <HsCommData/HsError.h>
#include <string>
namespace Vision {
/** @brief PCL 位姿精修的运行参数键名：maxCorr、maxIter、minFitness */
struct PoseRefineKey {
    static constexpr const char* maxCorr = "maxCorr";
    static constexpr const char* maxIter = "maxIter";
    static constexpr const char* minFitness = "minFitness";
};
/** @brief PCL 位姿精修算法的参数对象，load 从 ToolParam 读出运行参数和判定参数 */
class ToolParaPoseRefine : public ToolParaBase {
public:
    static const char* typeId() { return "ToolParaPoseRefine"; }
    const char* typeName() const override { return typeId(); }
    /** @brief PCL 位姿精修的运行参数：最大对应距离 maxCorr、最大迭代次数 maxIter、拟合度上限 minFitness */
    struct Run {
        double maxCorr;
        int maxIter;
        double minFitness; ///< fitness 上限（ICP score / RMSE）
        Run() : maxCorr(5.0), maxIter(50), minFitness(1.0e9) {}
    };
    Run run;
    int loadCode() const { return loadCode_; }
    void load(const ToolParam& src) override {
        loadCode_ = HS_OK;
        const ParamMap& runMap = src.run;
        run.maxCorr = runMap.value(PoseRefineKey::maxCorr).toDouble(5.0);
        run.maxIter = runMap.value(PoseRefineKey::maxIter).toInt(50);
        run.minFitness = runMap.value(PoseRefineKey::minFitness).toDouble(1.0e9);
        if (run.minFitness < 0.0) run.minFitness = 0.0;
        judge = src.judge;
    }
private:
    int loadCode_ = HS_OK;
};
}
#endif