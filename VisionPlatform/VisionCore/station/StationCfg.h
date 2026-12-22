/**
 * @file StationCfg.h
 * @brief 工站配方配置：多条 JobCfg、绑定设备与运行界面布局
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_STATIONCONFIG_H
#define VISION_STATIONCONFIG_H
#include "VisionCoreExport.h"

#include "HardwareDevice.h"
#include "JobCfg.h"
#include "StationEnums.h"
#include <string>
#include <vector>

namespace Vision {

/** @class RuntimePane @brief 运行态一个图像格：底图来源与多路叠加 */
struct RuntimePane {
    ObjectId imageToolId;
    std::vector<ObjectId> overlayToolIds;
    bool showOverlay;
    bool enabled;
    RuntimePane()
        : showOverlay(true)
        , enabled(true)
    {}
};

/** @class RuntimeView @brief 工站运行主界面布局（随方案存盘，不是本机设置） */
struct VISIONCORE_API RuntimeView {
    int rows;
    int cols;
    bool showStats;
    bool showHistory;
    bool showSideButtons;
    std::vector<RuntimePane> panes;
    RuntimeView()
        : rows(1)
        , cols(1)
        , showStats(true)
        , showHistory(true)
        , showSideButtons(true)
    {}
    int slotCount() const;
    void normalize();
};

/**
 * @class StationCfg
 * @brief 工站配方配置：多条 JobCfg、绑定设备与运行界面布局
 */
struct StationCfg {
    ObjectId id;
    std::string name;
    std::string stationCode;
    bool enabled;
    JobSchedule jobSchedule;
    std::vector<DeviceRef> boundDevices;
    std::vector<StationResourceBinding> resources;
    StationCameraScope cameraScope;
    std::vector<JobCfg> jobs;
    std::string commChannelId;
    int timeoutMs;
    FailPolicy failPolicy;
    RuntimeView runtimeView;
    StationCfg()
        : enabled(true)
        , jobSchedule(JobSchedule::ScheduleSequence)
        , timeoutMs(500)
        , failPolicy(FailPolicy::FailStopStation)
    {}
};

}

#endif
