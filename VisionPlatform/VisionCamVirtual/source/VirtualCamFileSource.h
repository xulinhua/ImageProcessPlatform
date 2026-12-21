/**
 * @file VirtualCamFileSource.h
 * @brief 虚拟相机：从文件/目录读图（stb_image）
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_VIRTUAL_CAM_FILE_SOURCE_H
#define VISION_VIRTUAL_CAM_FILE_SOURCE_H
#include "VisionCamVirtualExport.h"

#include "ParamValue.h"
#include <HsCommData/HsImage.h>
#include <stdint.h>
#include <string>
#include <vector>

namespace Vision {

/**
 * @class VirtualCamFileSource
 * @brief 虚拟相机文件源。无 Qt、无硬件 SDK、不含方案类型
 */
class VISION_CAM_VIRTUAL_API VirtualCamFileSource {
public:
    /** @brief 目录下的图像文件列表；path 为文件则只含它自己 */
    static std::vector<std::string> imageFiles(const std::string& path);
    /**
     * @brief 读一帧。sourceMode 为 file 时固定该文件，否则按目录循环
     * @param runtime 进出：Index、GrabPath、LastFile
     * @param err 失败原因
     */
    static HsCommData::HsImage grab(const std::string& path, const std::string& sourceMode,
                                    ParamMap* runtime, int64_t frameId, std::string* err);
};

}

#endif
