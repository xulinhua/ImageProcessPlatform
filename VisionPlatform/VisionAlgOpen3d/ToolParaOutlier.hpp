/**
 * @file ToolParaOutlier.hpp
 * @brief Open3D 算法库中离群点去除的参数类型，保存邻域点数 meanK 和标准差倍数 stddev
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_TOOLPARAOUTLIER_H
#define VISION_TOOLPARAOUTLIER_H
#include "ToolParaBase.h"
#include <HsCommData/HsError.h>
#include <string>
namespace Vision {
/** @brief Open3D 算法库中离群点去除运行参数的键名：邻域点数 meanK，标准差倍数 stddev */
struct OutlierKey {
    static constexpr const char* meanK = "meanK";
    static constexpr const char* stddev = "stddev";
};
/** @brief Open3D 算法库的离群点去除参数对象，从 ToolParam 的 run 段读出邻域点数和标准差倍数 */
class ToolParaOutlier : public ToolParaBase {
public:
    static const char* typeId() { return "ToolParaOutlier"; }
    const char* typeName() const override { return typeId(); }
    /** @brief Open3D 算法库中离群点去除的运行参数：邻域点数 meanK 默认 50，标准差倍数 stddev 默认 1.0 */
    struct Run {
        int meanK;
        double stddev;
        Run() : meanK(50), stddev(1.0) {}
    };
    Run run;
    int loadCode() const { return loadCode_; }
    void load(const ToolParam& src) override {
        loadCode_ = HS_OK;
        const ParamMap& runMap = src.run;
        run.meanK = runMap.value(OutlierKey::meanK).toInt(50);
        run.stddev = runMap.value(OutlierKey::stddev).toDouble(1.0);
        judge = src.judge;
    }
private:
    int loadCode_ = HS_OK;
};
}
#endif
