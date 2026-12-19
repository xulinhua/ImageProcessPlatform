/**
 * @file ToolParaCrop.hpp
 * @brief Open3D 算法库中点云裁剪的参数类型，保存包围盒下限 minX、minY、minZ 和上限 maxX、maxY、maxZ
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_TOOLPARACROP_H
#define VISION_TOOLPARACROP_H
#include "ToolParaBase.h"
#include <HsCommData/HsError.h>
#include <string>
namespace Vision {
/** @brief Open3D 算法库中裁剪运行参数的键名：包围盒下限 minX、minY、minZ，上限 maxX、maxY、maxZ */
struct CropKey {
    static constexpr const char* minX = "minX";
    static constexpr const char* minY = "minY";
    static constexpr const char* minZ = "minZ";
    static constexpr const char* maxX = "maxX";
    static constexpr const char* maxY = "maxY";
    static constexpr const char* maxZ = "maxZ";
};
/** @brief Open3D 算法库的裁剪参数对象，从 ToolParam 的 run 段读出包围盒范围 */
class ToolParaCrop : public ToolParaBase {
public:
    static const char* typeId() { return "ToolParaCrop"; }
    const char* typeName() const override { return typeId(); }
    /** @brief Open3D 算法库中裁剪的运行参数：包围盒下限 minX、minY、minZ 默认 -1e9，上限 maxX、maxY、maxZ 默认 1e9 */
    struct Run {
        double minX;
        double minY;
        double minZ;
        double maxX;
        double maxY;
        double maxZ;
        Run() : minX(-1e9), minY(-1e9), minZ(-1e9), maxX(1e9), maxY(1e9), maxZ(1e9) {}
    };
    Run run;
    int loadCode() const { return loadCode_; }
    void load(const ToolParam& src) override {
        loadCode_ = HS_OK;
        const ParamMap& runMap = src.run;
        run.minX = runMap.value(CropKey::minX).toDouble(-1e9);
        run.minY = runMap.value(CropKey::minY).toDouble(-1e9);
        run.minZ = runMap.value(CropKey::minZ).toDouble(-1e9);
        run.maxX = runMap.value(CropKey::maxX).toDouble(1e9);
        run.maxY = runMap.value(CropKey::maxY).toDouble(1e9);
        run.maxZ = runMap.value(CropKey::maxZ).toDouble(1e9);
        judge = src.judge;
    }
private:
    int loadCode_ = HS_OK;
};
}
#endif
