/**
 * @file ToolParaNormals.hpp
 * @brief Open3D 算法库中法线估计的参数类型，保存邻域搜索半径 radius，默认 5.0
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_TOOLPARANORMALS_H
#define VISION_TOOLPARANORMALS_H
#include "ToolParaBase.h"
#include <HsCommData/HsError.h>
#include <string>
namespace Vision {
/** @brief Open3D 算法库中法线估计运行参数的键名：邻域搜索半径 radius */
struct NormalsKey {
    static constexpr const char* radius = "radius";
};
/** @brief Open3D 算法库的法线估计参数对象，从 ToolParam 的 run 段读出邻域搜索半径 */
class ToolParaNormals : public ToolParaBase {
public:
    static const char* typeId() { return "ToolParaNormals"; }
    const char* typeName() const override { return typeId(); }
    /** @brief Open3D 算法库中法线估计的运行参数：邻域搜索半径 radius 默认 5.0 */
    struct Run {
        double radius;
        Run() : radius(5.0) {}
    };
    Run run;
    int loadCode() const { return loadCode_; }
    void load(const ToolParam& src) override {
        loadCode_ = HS_OK;
        const ParamMap& runMap = src.run;
        run.radius = runMap.value(NormalsKey::radius).toDouble(5.0);
        judge = src.judge;
    }
private:
    int loadCode_ = HS_OK;
};
}
#endif
