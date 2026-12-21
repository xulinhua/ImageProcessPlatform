/**
 * @file HikCamera.h
 * @brief 海康机器人（MVS / MvCameraControl）相机实现，位于 Plugin.Cam.Hikvision.dll
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_HIK_CAMERA_H
#define VISION_HIK_CAMERA_H

#include "ICamera.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <vector>

namespace Vision {

/**
 * @class HikCamera
 * @brief 海康 MVS 相机实现，由 CameraLibMgr 经 C 导出创建
 */
class HikCamera : public ICamera {
public:
    /** @brief 构造相机实例并初始化同步原语 */
    HikCamera();
    /** @brief 关闭设备并释放资源 */
    ~HikCamera();

    /** @brief 枚举本机该厂商相机 */
    static std::vector<CameraDeviceInfo> enumerateDevices();

    /** @brief 返回厂商键 */
    std::string vendorId() const;
    /** @brief 返回当前打开的序列号；未打开可为空 */
    std::string serialNumber() const;
    /** @brief 打开设备，不开始取流、不强制改触发模式 */
    bool open(const ParamMap& params);
    /** @brief 停止取流、注销回调并关闭设备 */
    void close();
    /** @brief 是否已打开 */
    bool isOpen() const;
    /** @brief 开始取流；回调模式须先 setFrameCallback */
    bool startGrabbing();
    /** @brief 停止取流，保持打开 */
    bool stopGrabbing();
    /** @brief 是否正在取流 */
    bool isGrabbing() const;

    /** @brief 设置触发模式 */
    bool setTriggerMode(CameraTriggerMode mode);
    /** @brief 读取触发模式 */
    bool getTriggerMode(CameraTriggerMode* mode);
    /** @brief 设置触发源符号（如 Software、Line1） */
    bool setTriggerSource(const std::string& sourceSymbol);
    /** @brief 读取触发源符号 */
    bool getTriggerSource(std::string* sourceSymbol);
    /** @brief 发送软触发 */
    bool executeSoftwareTrigger();

    /** @brief 同步取一帧；须已 open 且 startGrabbing */
    HsCommData::HsImage grab(int64_t frameId, int timeoutMs, std::string* err);

    /** @brief 注册帧回调；须在 startGrabbing 前调用 */
    bool setFrameCallback(CameraFrameCallback cb, void* user);
    /** @brief 清除帧回调 */
    bool clearFrameCallback();
    /** @brief 注册设备事件回调（断线等） */
    bool setEventCallback(CameraEventCallback cb, void* user);
    /** @brief 清除事件回调 */
    bool clearEventCallback();
    /** @brief 设置内部缓冲帧数 */
    bool setBufferCount(unsigned int count);

    /** @brief 读取曝光时间（微秒） */
    bool getExposure(double* us);
    /** @brief 设置曝光时间（微秒） */
    bool setExposure(double us);
    /** @brief 读取曝光范围 */
    bool getExposureRange(double* minUs, double* maxUs);
    /** @brief 读取增益 */
    bool getGain(double* gain);
    /** @brief 设置增益 */
    bool setGain(double gain);
    /** @brief 读取增益范围 */
    bool getGainRange(double* minGain, double* maxGain);

    /** @brief 读取帧率 */
    bool getFrameRate(double* fps);
    /** @brief 设置帧率 */
    bool setFrameRate(double fps);
    /** @brief 读取图像宽度 */
    bool getWidth(int64_t* w);
    /** @brief 读取图像高度 */
    bool getHeight(int64_t* h);
    /** @brief 设置图像宽度 */
    bool setWidth(int64_t w);
    /** @brief 设置图像高度 */
    bool setHeight(int64_t h);
    /** @brief 读取水平偏移 */
    bool getOffsetX(int64_t* x);
    /** @brief 读取垂直偏移 */
    bool getOffsetY(int64_t* y);
    /** @brief 设置水平偏移 */
    bool setOffsetX(int64_t x);
    /** @brief 设置垂直偏移 */
    bool setOffsetY(int64_t y);
    /** @brief 读取像素格式符号 */
    bool getPixelFormat(std::string* symbol);
    /** @brief 设置像素格式符号 */
    bool setPixelFormat(const std::string& symbol);

    /** @brief 读取整型特征 */
    bool getFeatureInt(const char* name, int64_t* value);
    /** @brief 写入整型特征 */
    bool setFeatureInt(const char* name, int64_t value);
    /** @brief 读取整型特征范围 */
    bool getFeatureIntRange(const char* name, int64_t* minV, int64_t* maxV);
    /** @brief 读取浮点特征 */
    bool getFeatureFloat(const char* name, double* value);
    /** @brief 写入浮点特征 */
    bool setFeatureFloat(const char* name, double value);
    /** @brief 读取浮点特征范围 */
    bool getFeatureFloatRange(const char* name, double* minV, double* maxV);
    /** @brief 读取布尔特征 */
    bool getFeatureBool(const char* name, bool* value);
    /** @brief 写入布尔特征 */
    bool setFeatureBool(const char* name, bool value);
    /** @brief 读取枚举特征符号 */
    bool getFeatureEnum(const char* name, std::string* symbol);
    /** @brief 写入枚举特征符号 */
    bool setFeatureEnum(const char* name, const char* symbol);
    /** @brief 读取字符串特征 */
    bool getFeatureString(const char* name, std::string* value);
    /** @brief 写入字符串特征 */
    bool setFeatureString(const char* name, const char* value);
    /** @brief 执行命令特征 */
    bool executeCommand(const char* name);

    /** @brief 最近一次统一错误码 */
    CameraErrorCode lastErrorCode() const;
    /** @brief 最近一次错误文本 */
    std::string lastError() const;

    /** @brief SDK 帧到达入口（由 MVS 回调转发） */
    void onSdkFrame(unsigned char* data, void* pInfo);
    /** @brief SDK 异常/断线等消息入口 */
    void onSdkException(unsigned int msgType);

private:
    /** @brief 写入错误码与错误文本 */
    void setError(CameraErrorCode code, const std::string& msg);
    /** @brief 未打开时写入错误并返回 false */
    bool ensureOpen();
    /** @brief 在已持锁时把触发模式写入 SDK */
    bool applyTriggerModeUnlocked(CameraTriggerMode mode);

    void* m_handle;                    ///< SDK 设备句柄，未打开时为空
    bool m_open;                       ///< 是否已打开
    bool m_grabbing;                   ///< 是否正在取流
    CameraTriggerMode m_triggerMode;   ///< 当前触发模式缓存
    std::string m_triggerSource;       ///< 当前触发源符号缓存
    std::string m_error;               ///< 最近一次错误文本
    CameraErrorCode m_errorCode;       ///< 最近一次统一错误码
    std::string m_serial;              ///< 当前打开的序列号

    CameraFrameCallback m_frameCb;     ///< 帧回调函数指针
    void* m_frameUser;                 ///< 帧回调用户数据
    CameraEventCallback m_eventCb;     ///< 事件回调函数指针
    void* m_eventUser;                 ///< 事件回调用户数据
    int64_t m_callbackFrameId;         ///< 回调帧序号计数

    CRITICAL_SECTION m_lock;           ///< 保护句柄与状态的临界区
    bool m_lockInit;                   ///< 临界区是否已初始化
};

}

#endif
