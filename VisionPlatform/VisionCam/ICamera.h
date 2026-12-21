/**
 * @file ICamera.h
 * @brief 相机抽象基类（VisionCam.dll；实现位于 Plugin.Cam.* DLL）
 * @author Hoson
 *
 * 设计要点：
 * - open 只创建设备句柄，不强制 TriggerMode=Off，也不自动 StartGrabbing
 * - 触发、取流、参数均在打开后、取流前配置；硬触发超时不得改模式
 * - 帧回调使用 C 函数指针跨越 DLL，禁止 std::function
 * - 同步 grab 与帧回调互斥（与华睿/海康 SDK 一致）
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_ICAMERA_H
#define VISION_ICAMERA_H

#include "CameraTypes.h"
#include "VisionCamExport.h"
#include <HsCommData/HsImage.h>
#include <stdint.h>
#include <string>

namespace Vision {

/** @brief 帧回调：image 仅在回调返回前有效；勿长时间阻塞 */
typedef void (*CameraFrameCallback)(const HsCommData::HsImage* image, void* user);

/** @brief 设备事件回调（断线/重连/错误）；message 可空 */
typedef void (*CameraEventCallback)(int eventCode, const char* message, void* user);

/**
 * @class ICamera
 * @brief 单台相机：生命周期、触发、同步/异步取流、参数与恢复
 */
class VISION_CAM_BASE_API ICamera {
public:
    virtual ~ICamera() {}

    /** @brief 厂商键，如 huaray */
    virtual std::string vendorId() const = 0;
    /** @brief 当前打开的序列号；未打开可为空 */
    virtual std::string serialNumber() const = 0;

    /**
     * @brief 打开设备（不开始取流，不改触发模式）
     * @param params 至少含 serialNumber；可选其它厂商参数
     */
    virtual bool open(const ParamMap& params) = 0;
    /** @brief 停止取流、注销回调并关闭设备 */
    virtual void close() = 0;
    /** @brief 是否处于打开状态（断线后必须为 false） */
    virtual bool isOpen() const = 0;

    /** @brief 开始取流；回调模式须先 setFrameCallback */
    virtual bool startGrabbing() = 0;
    /** @brief 停止取流（保持打开，可改触发后再 start） */
    virtual bool stopGrabbing() = 0;
    /** @brief 是否正在取流 */
    virtual bool isGrabbing() const = 0;

    /**
     * @brief 设置触发模式
     * Hardware 会打开 TriggerMode，并使用当前/默认线触发源
     */
    virtual bool setTriggerMode(CameraTriggerMode mode) = 0;
    /** @brief 读取当前逻辑触发模式 */
    virtual bool getTriggerMode(CameraTriggerMode* mode) = 0;
    /** @brief 设置 TriggerSource 符号，如 Software / Line0 / Line1 */
    virtual bool setTriggerSource(const std::string& sourceSymbol) = 0;
    /** @brief 读取 TriggerSource 符号 */
    virtual bool getTriggerSource(std::string* sourceSymbol) = 0;
    /** @brief 执行软触发命令 TriggerSoftware */
    virtual bool executeSoftwareTrigger() = 0;

    /**
     * @brief 同步取一帧
     * 超时且当前为软触发时，会再发一次软触发并重试；硬触发模式不改模式、不发软触发
     * 与帧回调互斥
     */
    virtual HsCommData::HsImage grab(int64_t frameId, int timeoutMs, std::string* err) = 0;

    /**
     * @brief 注册帧回调（C ABI）；须在 startGrabbing 前调用
     * 传空 cb 等同 clearFrameCallback
     */
    virtual bool setFrameCallback(CameraFrameCallback cb, void* user) = 0;
    /** @brief 清除帧回调 */
    virtual bool clearFrameCallback() = 0;

    /** @brief 注册断线等事件回调 */
    virtual bool setEventCallback(CameraEventCallback cb, void* user) = 0;
    /** @brief 清除事件回调 */
    virtual bool clearEventCallback() = 0;

    /** @brief 取流缓冲节点数；须在 startGrabbing 前；SDK 不支持则返回 Unsupported */
    virtual bool setBufferCount(unsigned int count) = 0;

    /** @brief 读曝光时间，单位微秒 */
    virtual bool getExposure(double* us) = 0;
    /** @brief 写曝光时间，单位微秒 */
    virtual bool setExposure(double us) = 0;
    /** @brief 查询曝光可设区间（微秒） */
    virtual bool getExposureRange(double* minUs, double* maxUs) = 0;
    /** @brief 读增益；具体特征名由厂商实现决定 */
    virtual bool getGain(double* gain) = 0;
    /** @brief 写增益；越界或只读时返回 false */
    virtual bool setGain(double gain) = 0;
    /** @brief 查询增益可设区间 */
    virtual bool getGainRange(double* minGain, double* maxGain) = 0;

    /** @brief 读采集帧率或 ResultingFrameRate（fps） */
    virtual bool getFrameRate(double* fps) = 0;
    /** @brief 写 AcquisitionFrameRate */
    virtual bool setFrameRate(double fps) = 0;
    /** @brief 读当前 ROI 宽度（像素） */
    virtual bool getWidth(int64_t* w) = 0;
    /** @brief 读当前 ROI 高度（像素） */
    virtual bool getHeight(int64_t* h) = 0;
    /** @brief 写 ROI 宽度；通常须停流且满足步进对齐 */
    virtual bool setWidth(int64_t w) = 0;
    /** @brief 写 ROI 高度；通常须停流且满足步进对齐 */
    virtual bool setHeight(int64_t h) = 0;
    /** @brief 读 ROI 水平偏移 OffsetX */
    virtual bool getOffsetX(int64_t* x) = 0;
    /** @brief 读 ROI 垂直偏移 OffsetY */
    virtual bool getOffsetY(int64_t* y) = 0;
    /** @brief 写 OffsetX */
    virtual bool setOffsetX(int64_t x) = 0;
    /** @brief 写 OffsetY */
    virtual bool setOffsetY(int64_t y) = 0;
    /** @brief 读 PixelFormat 枚举符号 */
    virtual bool getPixelFormat(std::string* symbol) = 0;
    /** @brief 写 PixelFormat；格式切换常需停流 */
    virtual bool setPixelFormat(const std::string& symbol) = 0;

    /** @brief 按名读整型 GenICam 特征 */
    virtual bool getFeatureInt(const char* name, int64_t* value) = 0;
    /** @brief 按名写整型 GenICam 特征 */
    virtual bool setFeatureInt(const char* name, int64_t value) = 0;
    /** @brief 查询整型特征的最小/最大值 */
    virtual bool getFeatureIntRange(const char* name, int64_t* minV, int64_t* maxV) = 0;
    /** @brief 按名读浮点 GenICam 特征 */
    virtual bool getFeatureFloat(const char* name, double* value) = 0;
    /** @brief 按名写浮点 GenICam 特征 */
    virtual bool setFeatureFloat(const char* name, double value) = 0;
    /** @brief 查询浮点特征的最小/最大值 */
    virtual bool getFeatureFloatRange(const char* name, double* minV, double* maxV) = 0;
    /** @brief 按名读布尔 GenICam 特征 */
    virtual bool getFeatureBool(const char* name, bool* value) = 0;
    /** @brief 按名写布尔 GenICam 特征 */
    virtual bool setFeatureBool(const char* name, bool value) = 0;
    /** @brief 按名读枚举特征当前符号 */
    virtual bool getFeatureEnum(const char* name, std::string* symbol) = 0;
    /** @brief 按名写枚举特征符号 */
    virtual bool setFeatureEnum(const char* name, const char* symbol) = 0;
    /** @brief 按名读字符串特征 */
    virtual bool getFeatureString(const char* name, std::string* value) = 0;
    /** @brief 按名写字符串特征 */
    virtual bool setFeatureString(const char* name, const char* value) = 0;
    /** @brief 执行 GenICam Command 节点 */
    virtual bool executeCommand(const char* name) = 0;

    /** @brief 最近一次失败的错误码 */
    virtual CameraErrorCode lastErrorCode() const = 0;
    /** @brief 最近一次失败的可读说明 */
    virtual std::string lastError() const = 0;
};

}

#endif
