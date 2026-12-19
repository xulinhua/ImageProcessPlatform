/**
 * @file ToolParaCloudToDepth.hpp
 * @brief Open3D 插件中点云转深度图的参数类型，保存焦距 fx、fy，主点 cx、cy，图像宽 width、高 height
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_TOOLPARACLOUDTODEPTH_H
#define VISION_TOOLPARACLOUDTODEPTH_H
#include "ToolParaBase.h"
#include <HsCommData/HsError.h>
#include <string>
namespace Vision {
/** @brief Open3D 点云转深度图插件中运行参数的键名：焦距 fx、fy，主点 cx、cy，图像宽 width、高 height */
struct CloudToDepthKey {
    static constexpr const char* fx = "fx";
    static constexpr const char* fy = "fy";
    static constexpr const char* cx = "cx";
    static constexpr const char* cy = "cy";
    static constexpr const char* width = "width";
    static constexpr const char* height = "height";
};
/** @brief Open3D 点云转深度图插件的参数对象，从 ToolParam 的 run 段读出相机内参和图像尺寸 */
class ToolParaCloudToDepth : public ToolParaBase {
public:
    static const char* typeId() { return "ToolParaCloudToDepth"; }
    const char* typeName() const override { return typeId(); }
    /** @brief Open3D 点云转深度图的运行参数：焦距 fx、fy 默认 1000，主点 cx 默认 320、cy 默认 240，宽 width 默认 640、高 height 默认 480 */
    struct Run {
        double fx;
        double fy;
        double cx;
        double cy;
        int width;
        int height;
        Run() : fx(1000), fy(1000), cx(320), cy(240), width(640), height(480) {}
    };
    Run run;
    int loadCode() const { return loadCode_; }
    void load(const ToolParam& src) override {
        loadCode_ = HS_OK;
        const ParamMap& runMap = src.run;
        run.fx = runMap.value(CloudToDepthKey::fx).toDouble(1000);
        run.fy = runMap.value(CloudToDepthKey::fy).toDouble(1000);
        run.cx = runMap.value(CloudToDepthKey::cx).toDouble(320);
        run.cy = runMap.value(CloudToDepthKey::cy).toDouble(240);
        run.width = runMap.value(CloudToDepthKey::width).toInt(640);
        run.height = runMap.value(CloudToDepthKey::height).toInt(480);
        judge = src.judge;
    }
private:
    int loadCode_ = HS_OK;
};
}
#endif
