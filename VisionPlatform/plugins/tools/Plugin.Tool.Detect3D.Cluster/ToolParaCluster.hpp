/**
 * @file ToolParaCluster.hpp
 * @brief 工具中点云聚类的参数类型，保存聚类距离 tolerance 和最小簇点数 minSize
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
/** @brief 点云聚类工具的运行参数键名：tolerance 和 minSize */
struct ClusterKey {
    static constexpr const char* tolerance = "tolerance";
    static constexpr const char* minSize = "minSize";
};
/** @brief 点云聚类工具的参数对象，保存从 ToolParam 读出的聚类运行参数 */
class ToolParaCluster : public ToolParaBase {
public:
    static const char* typeId() { return "ToolParaCluster"; }
    const char* typeName() const override { return typeId(); }
    /** @brief 点云聚类工具的运行参数：聚类距离和最小簇点数 */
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
