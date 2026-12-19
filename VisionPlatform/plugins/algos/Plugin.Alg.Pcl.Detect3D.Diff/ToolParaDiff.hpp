/**
 * @file ToolParaDiff.hpp
 * @brief PCL 插件中点云差异检测的参数类型，保存差异阈值 threshold，默认 1.0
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
/** @brief PCL 点云差异检测的运行参数键名：threshold */
struct DiffKey {
    static constexpr const char* threshold = "threshold";
};
/** @brief PCL 点云差异检测的参数对象，load 从 ToolParam 读出差异阈值和判定参数 */
class ToolParaDiff : public ToolParaBase {
public:
    static const char* typeId() { return "ToolParaDiff"; }
    const char* typeName() const override { return typeId(); }
    /** @brief PCL 点云差异检测的运行参数：差异阈值 threshold */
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
