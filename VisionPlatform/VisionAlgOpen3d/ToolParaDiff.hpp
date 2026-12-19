/**
 * @file ToolParaDiff.hpp
 * @brief Open3D 算法库中点云差异检测的参数类型，保存差异阈值 threshold，默认 1.0
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_TOOLPARADIFF_H
#define VISION_TOOLPARADIFF_H
#include "ToolParaBase.h"
#include <HsCommData/HsError.h>
#include <string>
namespace Vision {
/** @brief Open3D 算法库中点云差异检测运行参数的键名：差异阈值 threshold */
struct DiffKey {
    static constexpr const char* threshold = "threshold";
};
/** @brief Open3D 算法库的点云差异检测参数对象，从 ToolParam 的 run 段读出差异阈值 */
class ToolParaDiff : public ToolParaBase {
public:
    static const char* typeId() { return "ToolParaDiff"; }
    const char* typeName() const override { return typeId(); }
    /** @brief Open3D 点云差异检测的运行参数：差异阈值 threshold，默认 1.0 */
    struct Run {
        double threshold;
        Run() : threshold(1.0) {}
    };
    Run run;
    int loadCode() const { return loadCode_; }
    void load(const ToolParam& src) override {
        loadCode_ = HS_OK;
        const ParamMap& runMap = src.run;
        run.threshold = runMap.value(DiffKey::threshold).toDouble(1.0);
        judge = src.judge;
    }
private:
    int loadCode_ = HS_OK;
};
}
#endif
