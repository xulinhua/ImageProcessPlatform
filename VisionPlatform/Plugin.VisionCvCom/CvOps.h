/**
 * @file CvOps.h
 * @brief 声明 OpenCV 插件中对掩膜做开运算和闭运算的函数
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_CV_OPS_H
#define VISION_CV_OPS_H

#include "VisionCvComExport.h"

#include "opencvLib.h"

namespace Vision {

/**
 * @brief 掩膜开闭运算（椭圆核）。空掩膜直接返回。openR/closeR ≤0.4 跳过对应步
 */
VISION_CVCOM_API void morphOpenClose(const cv::Mat& bin, double openR, double closeR, cv::Mat*& out);

}

#endif
