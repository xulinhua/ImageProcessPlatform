/**
 * @file ToolParaCluster.hpp
 * @brief Open3D 插件中点云聚类的参数类型，保存聚类距离 tolerance 和最小簇点数 minSize
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_TOOLPARACLUSTER_H
#define VISION_TOOLPARACLUSTER_H
#include "ToolParaBase.h"
#include <HsCommData/HsError.h>
#include <string>
namespace Vision {
/** @brief 点云聚类的运行参数键名：聚类距离 tolerance 和最小簇点数 minSize */
struct ClusterKey {
    static constexpr const char* tolerance = "tolerance";
    static constexpr const char* minSize = "minSize";
};
/** @brief 点云聚类算法的参数对象，从 ToolParam 的 run 段读出聚类距离和最小簇点数 */
class ToolParaCluster : public ToolParaBase {
public:
    static const char* typeId() { return "ToolParaCluster"; }
    const char* typeName() const override { return typeId(); }
    /** @brief 点云聚类的运行参数：聚类距离 tolerance 和最小簇点数 minSize */
    struct Run {
        double tolerance;
        int minSize;
        Run() : tolerance(2.0), minSize(50) {}
    };
    Run run;
    int loadCode() const { return loadCode_; }
    void load(const ToolParam& src) override {
        loadCode_ = HS_OK;
        const ParamMap& runMap = src.run;
        run.tolerance = runMap.value(ClusterKey::tolerance).toDouble(2.0);
        run.minSize = runMap.value(ClusterKey::minSize).toInt(50);
        judge = src.judge;
    }
private:
    int loadCode_ = HS_OK;
};
}
#endif
