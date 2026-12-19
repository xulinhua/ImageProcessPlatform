/**
 * @file ToolParaIcp.hpp
 * @brief PCL 插件中 ICP 配准的参数类型，保存最大对应距离、最大迭代次数和 fitness 上限
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_TOOLPARAICP_H
#define VISION_TOOLPARAICP_H
#include "ToolParaBase.h"
#include <HsCommData/HsError.h>
#include <string>
namespace Vision {
/** @brief ICP 配准的运行参数在参数表中使用的键名 */
struct IcpKey {
    static constexpr const char* maxCorr = "maxCorr";
    static constexpr const char* maxIter = "maxIter";
    static constexpr const char* minFitness = "minFitness";
};
/** @brief PCL 版 ICP 配准的参数对象，从 ToolParam 的 run 段读出运行参数 */
class ToolParaIcp : public ToolParaBase {
public:
    static const char* typeId() { return "ToolParaIcp"; }
    const char* typeName() const override { return typeId(); }
    /** @brief ICP 运行参数：最大对应距离 maxCorr、最大迭代次数 maxIter 和 fitness 上限 minFitness */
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
        run.maxCorr = runMap.value(IcpKey::maxCorr).toDouble(5.0);
        run.maxIter = runMap.value(IcpKey::maxIter).toInt(50);
        run.minFitness = runMap.value(IcpKey::minFitness).toDouble(1.0e9);
        if (run.minFitness < 0.0) run.minFitness = 0.0;
        judge = src.judge;
    }
private:
    int loadCode_ = HS_OK;
};
}
#endif