/**
 * @file CameraLibMgr.h
 * @brief 进程内唯一相机管理单例：加载厂商 DLL、缓存句柄、转发全部相机操作
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_CAMERA_LIB_MGR_H
#define VISION_CAMERA_LIB_MGR_H

#include "ICamera.h"
#include "VisionCamExport.h"
#include <map>
#include <string>
#include <vector>

namespace Vision {

/**
 * @class CameraLibMgr
 * @brief 进程单例。无每厂商工厂类；插件以 C 导出注册 enumerate/create。
 */
class VISION_CAM_BASE_API CameraLibMgr {
public:
    /** @brief 进程内唯一实例 */
    static CameraLibMgr& instance();

    /** @brief 扫描 plugins\\cameras\\Plugin.*.dll 并解析 C 导出 */
    int loadAll();
    /** @brief 已加载则返回上次结果 */
    int ensureLoaded();

    /** @brief 合并各厂商枚举 */
    std::vector<CameraDeviceInfo> enumerateAll();
    /** @brief 是否已加载该厂商插件 */
    bool hasVendor(const std::string& vendorId) const;
    /** @brief 已加载厂商键列表 */
    std::vector<std::string> vendors() const;

    /**
     * @brief 打开并缓存相机（已打开则复用）
     * params 需含 vendor（或 cameraVendor）与 serialNumber（或 serial）
     */
    bool openCamera(const ParamMap& params, std::string* err = 0);
    /** @brief 关闭一台缓存相机 */
    bool closeCamera(const std::string& vendor, const std::string& serial);
    /** @brief 关闭全部已缓存相机并从管理器移除 */
    void closeAll();
    /** @brief 缓存中该相机是否仍处于打开状态 */
    bool isOpen(const std::string& vendor, const std::string& serial) const;

    /** @brief 对已打开相机开始取流 */
    bool startGrabbing(const std::string& vendor, const std::string& serial, std::string* err = 0);
    /** @brief 停止取流，句柄保持打开 */
    bool stopGrabbing(const std::string& vendor, const std::string& serial, std::string* err = 0);
    /** @brief 是否正在取流 */
    bool isGrabbing(const std::string& vendor, const std::string& serial) const;

    /** @brief 转发 setTriggerMode；Hardware 时打开线触发 */
    bool setTriggerMode(const std::string& vendor, const std::string& serial, CameraTriggerMode mode, std::string* err = 0);
    /** @brief 转发 getTriggerMode */
    bool getTriggerMode(const std::string& vendor, const std::string& serial, CameraTriggerMode* mode, std::string* err = 0);
    /** @brief 转发 TriggerSource 符号写入 */
    bool setTriggerSource(const std::string& vendor, const std::string& serial, const std::string& source, std::string* err = 0);
    /** @brief 转发 TriggerSource 符号读取 */
    bool getTriggerSource(const std::string& vendor, const std::string& serial, std::string* source, std::string* err = 0);
    /** @brief 对已打开相机执行一次软触发 */
    bool executeSoftwareTrigger(const std::string& vendor, const std::string& serial, std::string* err = 0);

    /**
     * @brief 同步取帧；相机须已 open+startGrabbing
     * 为兼容旧调用：若未打开则按 params 打开并按 Continuous 启动取流
     */
    HsCommData::HsImage grab(const ParamMap& params, int64_t frameId, int timeoutMs, std::string* err);

    /** @brief 注册帧回调；须在 startGrabbing 前 */
    bool setFrameCallback(const std::string& vendor, const std::string& serial, CameraFrameCallback cb, void* user, std::string* err = 0);
    /** @brief 清除帧回调 */
    bool clearFrameCallback(const std::string& vendor, const std::string& serial, std::string* err = 0);
    /** @brief 注册断线/错误等事件回调 */
    bool setEventCallback(const std::string& vendor, const std::string& serial, CameraEventCallback cb, void* user, std::string* err = 0);
    /** @brief 设置取流缓冲节点数；取流中调用会失败 */
    bool setBufferCount(const std::string& vendor, const std::string& serial, unsigned int count, std::string* err = 0);

    /** @brief 读曝光时间，单位微秒 */
    bool getExposure(const std::string& vendor, const std::string& serial, double* us, std::string* err = 0);
    /** @brief 写曝光（微秒） */
    bool setExposure(const std::string& vendor, const std::string& serial, double us, std::string* err = 0);
    /** @brief 查询曝光可设区间（微秒） */
    bool getExposureRange(const std::string& vendor, const std::string& serial, double* minUs, double* maxUs, std::string* err = 0);
    /** @brief 读模拟/数字增益（厂商特征名由插件决定） */
    bool getGain(const std::string& vendor, const std::string& serial, double* gain, std::string* err = 0);
    /** @brief 写增益；须落在 getGainRange 返回的区间内 */
    bool setGain(const std::string& vendor, const std::string& serial, double gain, std::string* err = 0);
    /** @brief 查询增益可设区间 */
    bool getGainRange(const std::string& vendor, const std::string& serial, double* minG, double* maxG, std::string* err = 0);

    /** @brief 读采集帧率或 ResultingFrameRate，单位 fps */
    bool getFrameRate(const std::string& vendor, const std::string& serial, double* fps, std::string* err = 0);
    /** @brief 写 AcquisitionFrameRate */
    bool setFrameRate(const std::string& vendor, const std::string& serial, double fps, std::string* err = 0);
    /** @brief 读 ROI 宽度 */
    bool getWidth(const std::string& vendor, const std::string& serial, int64_t* w, std::string* err = 0);
    /** @brief 读 ROI 高度 */
    bool getHeight(const std::string& vendor, const std::string& serial, int64_t* h, std::string* err = 0);
    /** @brief 写 ROI 宽度（通常需停流） */
    bool setWidth(const std::string& vendor, const std::string& serial, int64_t w, std::string* err = 0);
    /** @brief 写 ROI 高度（通常需停流） */
    bool setHeight(const std::string& vendor, const std::string& serial, int64_t h, std::string* err = 0);
    /** @brief 读 OffsetX */
    bool getOffsetX(const std::string& vendor, const std::string& serial, int64_t* x, std::string* err = 0);
    /** @brief 读 OffsetY */
    bool getOffsetY(const std::string& vendor, const std::string& serial, int64_t* y, std::string* err = 0);
    /** @brief 写 OffsetX */
    bool setOffsetX(const std::string& vendor, const std::string& serial, int64_t x, std::string* err = 0);
    /** @brief 写 OffsetY */
    bool setOffsetY(const std::string& vendor, const std::string& serial, int64_t y, std::string* err = 0);
    /** @brief 读 PixelFormat 符号 */
    bool getPixelFormat(const std::string& vendor, const std::string& serial, std::string* symbol, std::string* err = 0);
    /** @brief 写 PixelFormat 符号 */
    bool setPixelFormat(const std::string& vendor, const std::string& serial, const std::string& symbol, std::string* err = 0);

    /** @brief 按名读整型 GenICam 特征 */
    bool getFeatureInt(const std::string& vendor, const std::string& serial, const char* name, int64_t* value, std::string* err = 0);
    /** @brief 按名写整型 GenICam 特征 */
    bool setFeatureInt(const std::string& vendor, const std::string& serial, const char* name, int64_t value, std::string* err = 0);
    /** @brief 按名读浮点 GenICam 特征 */
    bool getFeatureFloat(const std::string& vendor, const std::string& serial, const char* name, double* value, std::string* err = 0);
    /** @brief 按名写浮点 GenICam 特征 */
    bool setFeatureFloat(const std::string& vendor, const std::string& serial, const char* name, double value, std::string* err = 0);
    /** @brief 按名读布尔 GenICam 特征 */
    bool getFeatureBool(const std::string& vendor, const std::string& serial, const char* name, bool* value, std::string* err = 0);
    /** @brief 按名写布尔 GenICam 特征 */
    bool setFeatureBool(const std::string& vendor, const std::string& serial, const char* name, bool value, std::string* err = 0);
    /** @brief 按名读枚举特征当前符号 */
    bool getFeatureEnum(const std::string& vendor, const std::string& serial, const char* name, std::string* symbol, std::string* err = 0);
    /** @brief 按名写枚举特征符号 */
    bool setFeatureEnum(const std::string& vendor, const std::string& serial, const char* name, const char* symbol, std::string* err = 0);
    /** @brief 按名读字符串特征 */
    bool getFeatureString(const std::string& vendor, const std::string& serial, const char* name, std::string* value, std::string* err = 0);
    /** @brief 按名写字符串特征 */
    bool setFeatureString(const std::string& vendor, const std::string& serial, const char* name, const char* value, std::string* err = 0);
    /** @brief 执行 GenICam Command 节点 */
    bool executeCommand(const std::string& vendor, const std::string& serial, const char* name, std::string* err = 0);

    /** @brief 已打开实例；未打开返回 0。所有权仍归 Mgr */
    ICamera* camera(const std::string& vendor, const std::string& serial) const;

private:
    /** @brief 私有构造，仅 instance() 使用 */
    CameraLibMgr();
    /** @brief 禁止拷贝构造（单例） */
    CameraLibMgr(const CameraLibMgr&);
    /** @brief 禁止赋值（单例） */
    CameraLibMgr& operator=(const CameraLibMgr&);

    /** @brief 按 vendor+serial 取已打开实例；失败时写入 err */
    ICamera* requireOpen(const std::string& vendor, const std::string& serial, std::string* err) const;
    /** @brief 按 params 创建厂商实例并 open，成功后写入缓存 */
    bool createAndOpen(const ParamMap& params, std::string* err);

    /** @brief Pimpl：已加载插件表与已打开相机缓存 */
    struct Impl;
    /** @brief 指向 Impl 的指针，构造时分配、析构时释放 */
    Impl* m;
};

/** @brief 加载相机厂商插件（等价 CameraLibMgr::instance().loadAll） */
VISION_CAM_BASE_API int loadCameraPlugins();

}

#endif
