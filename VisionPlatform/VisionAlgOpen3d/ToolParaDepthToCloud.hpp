/**
 * @file ToolParaDepthToCloud.hpp
 * @brief Open3D 算法库中深度图转点云的参数类型，保存焦距 fx、fy，主点 cx、cy 和深度比例 scale
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_TOOLPARADEPTHTOCLOUD_H
#define VISION_TOOLPARADEPTHTOCLOUD_H
#include "ToolParaBase.h"
#include <HsCommData/HsError.h>
#include <string>
namespace Vision {
/** @brief Open3D 算法库中深度图转点云运行参数的键名：焦距 fx、fy，主点 cx、cy，深度比例 scale */
struct DepthToCloudKey {
    static constexpr const char* fx = "fx";
    static constexpr const char* fy = "fy";
    static constexpr const char* cx = "cx";
    static constexpr const char* cy = "cy";
    static constexpr const char* scale = "scale";
};
/** @brief Open3D 算法库的深度图转点云参数对象，从 ToolParam 的 run 段读出相机内参和深度比例 */
class ToolParaDepthToCloud : public ToolParaBase {
public:
    static const char* typeId() { return "ToolParaDepthToCloud"; }
    const char* typeName() const override { return typeId(); }
    /** @brief Open3D 算法库中深度图转点云的运行参数：焦距 fx、fy 默认 1000，主点 cx 默认 320、cy 默认 240，深度比例 scale 默认 1.0 */
    struct Run {
        double fx;
        double fy;
        double cx;
        double cy;
        double scale;
        Run() : fx(1000), fy(1000), cx(320), cy(240), scale(1.0) {}
    };
    Run run;
    int loadCode() const { return loadCode_; }
    void load(const ToolParam& src) override {
        loadCode_ = HS_OK;
        const ParamMap& runMap = src.run;
        run.fx = runMap.value(DepthToCloudKey::fx).toDouble(1000);
        run.fy = runMap.value(DepthToCloudKey::fy).toDouble(1000);
        run.cx = runMap.value(DepthToCloudKey::cx).toDouble(320);
        run.cy = runMap.value(DepthToCloudKey::cy).toDouble(240);
        run.scale = runMap.value(DepthToCloudKey::scale).toDouble(1.0);
        judge = src.judge;
    }
private:
    int loadCode_ = HS_OK;
};
}
#endif
