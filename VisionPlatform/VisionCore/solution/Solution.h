/**
 * @file Solution.h
 * @brief 整包视觉方案 Solution（*.vpsol 根对象）
 * @author Hoson
 *
 * 相关类型见：
 * - job/JobCfg.h、station/StationCfg.h
 * - ToolCfg.h、HardwareDevice.h
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_SOLUTION_H
#define VISION_SOLUTION_H
#include "VisionCoreExport.h"

#include "HardwareDevice.h"
#include "StationCfg.h"
#include "CompositeDef.h"
#include "CommTypes.h"
#include "AppMode.h"
#include "VarStore.h"
#include "UiPage.h"
#include <string>
#include <vector>

namespace Vision {

/** @class Solution @brief 整包视觉方案（*.vpsol 根对象） */
struct VISIONCORE_API Solution {
    std::string name;
    std::string filePath;
    std::string lastSavedById;
    std::string lastSavedByName;
    std::string lastSavedAt;
    std::string platformVersion;
    std::vector<HardwareDevice> inventory;
    std::vector<ImageSourceConfig> imageSources;
    std::vector<CommChannel> commChannels;
    std::vector<StationCfg> stations;
    std::vector<CompositeDef> composites;
    VarStore globalVars;
    std::vector<UiPage> uiPages;
    RuntimeStationLayout runtimeStationLayout;
    bool dirty;
    bool haltAll;

    Solution()
        : runtimeStationLayout(RuntimeStationLayout::RuntimeStationsTabs)
        , dirty(false)
        , haltAll(false)
    {}

    StationCfg* findStationConfig(const ObjectId& id);
    JobCfg* findJobConfig(const ObjectId& id);
    ToolCfg* findTool(const ObjectId& id);
    const ToolCfg* findTool(const ObjectId& id) const;
    HardwareDevice* findDevice(const ObjectId& id);
    const HardwareDevice* findDevice(const ObjectId& id) const;
    ImageSourceConfig* findImageSource(const ObjectId& id);
    const ImageSourceConfig* findImageSource(const ObjectId& id) const;
    CommChannel* findCommChannel(const ObjectId& id);
    const CommChannel* findCommChannel(const ObjectId& id) const;
    const StationCfg* findStationConfig(const ObjectId& id) const;
    JobCfg* findJobCfgOfTool(const ObjectId& toolId, StationCfg** stationOut = 0);
    StationCfg* findStationCfgOfJob(const ObjectId& jobId);
    StationCfg* primaryStation();
    bool commitJob(const JobCfg& draft);
    bool commitStation(const StationCfg& draft);
    bool commitDevice(const HardwareDevice& draft);
    bool commitImageSource(const ImageSourceConfig& draft);
    static Solution makeEmpty();
};

}

#endif
