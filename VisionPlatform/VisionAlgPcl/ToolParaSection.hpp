/**
 * @file ToolParaSection.hpp
 * @brief PCL 算法库中点云截面提取的参数类型，保存截面带宽 band
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_TOOLPARASECTION_H
#define VISION_TOOLPARASECTION_H
#include "ToolParaBase.h"
#include <HsCommData/HsError.h>
#include <string>
namespace Vision {
/** @brief PCL 算法库中截面运行参数的键名：截面带宽 band */
struct SectionKey {
    static constexpr const char* band = "band";
};
/** @brief PCL 算法库的截面参数对象，从 ToolParam 的 run 段读出截面带宽 */
class ToolParaSection : public ToolParaBase {
public:
    static const char* typeId() { return "ToolParaSection"; }
    const char* typeName() const override { return typeId(); }
    /** @brief PCL 算法库中截面的运行参数：截面带宽 band，默认 1.0 */
    struct Run {
        double band;
        Run() : band(1.0) {}
    };
    Run run;
    int loadCode() const { return loadCode_; }
    void load(const ToolParam& src) override {
        loadCode_ = HS_OK;
        const ParamMap& runMap = src.run;
        run.band = runMap.value(SectionKey::band).toDouble(1.0);
        judge = src.judge;
    }
private:
    int loadCode_ = HS_OK;
};
}
#endif
