/**
 * @file HuarayCamera.h
 * @brief 华睿（iRAYPLE / MV Viewer IMV）相机实现，位于 Plugin.Cam.Huaray.dll
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_HUARAY_CAMERA_H
#define VISION_HUARAY_CAMERA_H

#include "ICamera.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <vector>

namespace Vision {

/**
 * @class HuarayCamera
 * @brief 华睿 iRAYPLE/IMV 相机实现，由 CameraLibMgr 经 C 导出创建
 */
class HuarayCamera : public ICamera {
public:
    /** @brief 构造相机实例并初始化同步原语 */
    HuarayCamera();
    /** @brief 关闭设备并释放资源 */
    ~HuarayCamera();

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

    /** @brief 将 Continuous/Software/Hardware 落到 TriggerMode 与 TriggerSource */
    bool setTriggerMode(CameraTriggerMode mode);
    /** @brief 由 TriggerMode/TriggerSource 还原逻辑触发模式 */
    bool getTriggerMode(CameraTriggerMode* mode);
    /** @brief 写 TriggerSource 符号（Software / Line0 / Line1 等） */
    bool setTriggerSource(const std::string& sourceSymbol);
    /** @brief 读当前 TriggerSource 符号 */
    bool getTriggerSource(std::string* sourceSymbol);
    /** @brief 执行 TriggerSoftware 命令 */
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
    /** @brief 设置 IMV 取流缓冲个数；取流中禁止修改 */
    bool setBufferCount(unsigned int count);

    /** @brief 读 ExposureTime，单位微秒 */
    bool getExposure(double* us);
    /** @brief 写 ExposureTime，单位微秒 */
    bool setExposure(double us);
    /** @brief 查询 ExposureTime 可设区间 */
    bool getExposureRange(double* minUs, double* maxUs);
    /** @brief 读增益：优先特征 Gain，失败回退 GainRaw */
    bool getGain(double* gain);
    /** @brief 写增益：优先 Gain，失败回退 GainRaw；须在可设区间内 */
    bool setGain(double gain);
    /** @brief 查询 Gain 或 GainRaw 的可设区间 */
    bool getGainRange(double* minGain, double* maxGain);

    /** @brief 读 AcquisitionFrameRate，失败则 ResultingFrameRate */
    bool getFrameRate(double* fps);
    /** @brief 写 AcquisitionFrameRate */
    bool setFrameRate(double fps);
    /** @brief 读 ROI Width */
    bool getWidth(int64_t* w);
    /** @brief 读 ROI Height */
    bool getHeight(int64_t* h);
    /** @brief 写 ROI Width（通常需停流） */
    bool setWidth(int64_t w);
    /** @brief 写 ROI Height（通常需停流） */
    bool setHeight(int64_t h);
    /** @brief 读 OffsetX */
    bool getOffsetX(int64_t* x);
    /** @brief 读 OffsetY */
    bool getOffsetY(int64_t* y);
    /** @brief 写 OffsetX */
    bool setOffsetX(int64_t x);
    /** @brief 写 OffsetY */
    bool setOffsetY(int64_t y);
    /** @brief 读 PixelFormat 枚举符号 */
    bool getPixelFormat(std::string* symbol);
    /** @brief 写 PixelFormat；切换时常需停流 */
    bool setPixelFormat(const std::string& symbol);

    /** @brief IMV 按名读整型特征 */
    bool getFeatureInt(const char* name, int64_t* value);
    /** @brief IMV 按名写整型特征 */
    bool setFeatureInt(const char* name, int64_t value);
    /** @brief 查询整型特征 min/max */
    bool getFeatureIntRange(const char* name, int64_t* minV, int64_t* maxV);
    /** @brief IMV 按名读浮点特征 */
    bool getFeatureFloat(const char* name, double* value);
    /** @brief IMV 按名写浮点特征 */
    bool setFeatureFloat(const char* name, double value);
    /** @brief 查询浮点特征 min/max */
    bool getFeatureFloatRange(const char* name, double* minV, double* maxV);
    /** @brief IMV 按名读布尔特征 */
    bool getFeatureBool(const char* name, bool* value);
    /** @brief IMV 按名写布尔特征 */
    bool setFeatureBool(const char* name, bool value);
    /** @brief 读枚举特征当前符号 */
    bool getFeatureEnum(const char* name, std::string* symbol);
    /** @brief 写枚举特征符号 */
    bool setFeatureEnum(const char* name, const char* symbol);
    /** @brief 读字符串特征 */
    bool getFeatureString(const char* name, std::string* value);
    /** @brief 写字符串特征 */
    bool setFeatureString(const char* name, const char* value);
    /** @brief 执行 Command 节点（如 TriggerSoftware） */
    bool executeCommand(const char* name);

    /** @brief 最近一次统一错误码 */
    CameraErrorCode lastErrorCode() const;
    /** @brief 最近一次错误文本 */
    std::string lastError() const;

    /** @brief SDK 帧到达入口，转发到用户帧回调 */
    void onSdkFrame(void* pFrame);
    /** @brief SDK 连接/断线事件入口，转发到用户事件回调 */
    void onSdkConnect(int evType);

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
