# 相机封装（VisionCam）

## 1. 工程与 DLL

| 工程 | 产出 DLL | 角色 |
|------|----------|------|
| VisionCam | VisionCam.dll | `ICamera` 抽象基类 + 进程单例 `CameraLibMgr` |
| Plugin.Cam.Huaray | plugins/cameras/Plugin.Cam.Huaray.dll | 华睿 iRAYPLE / IMV 真机 |
| Plugin.Cam.Hikvision | plugins/cameras/Plugin.Cam.Hikvision.dll | 海康 MVS / MvCameraControl 真机 |
| Plugin.Cam.Basler | plugins/cameras/Plugin.Cam.Basler.dll | Basler pylon 真机 |
| VisionCamVirtual | VisionCamVirtual.dll | 虚拟相机（单文件 / 文件夹源） |

部署时复制：**VisionCam.dll** + 对应厂商插件 DLL + 厂商 SDK 运行库。不需要、也不应存在「每厂商一个工厂类」；统一由 `CameraLibMgr` 加载 `plugins\\cameras\\Plugin.*.dll`，解析 C 导出完成枚举与创建。

## 2. C 导出约定

各厂商 DLL 导出（见 `CameraPluginEntry.h`）：

- `VisionCamPlugin_ApiVersion`
- `VisionCamPlugin_VendorId` / `VisionCamPlugin_DisplayName`
- `VisionCamPlugin_Enumerate`
- `VisionCamPlugin_CreateCamera`

`CameraLibMgr::loadAll` 扫描插件目录；加载失败会经 `LogMgr::writeSystem` 记录（含插件路径/原因）。

## 3. 生命周期与触发

- `open`：只建立连接，**不**自动 `startGrabbing`，**不**强制把触发改成 Off。
- `startGrabbing` / `stopGrabbing`：开始/停止取流；停止后设备仍保持打开，可改触发再开流。
- `grab`：同步取一帧；须已 open 且正在取流。黑图在现场灯关时属正常，不算转换失败。
- 帧回调：须先 `setFrameCallback`，再 `startGrabbing`；回调返回前图像指针有效，勿长时间阻塞。
- 硬触发：`setTriggerMode(Hardware)` + `setTriggerSource`（如 `Line1`），再取流；软触发用 `executeSoftwareTrigger`。

## 4. 参数与错误

曝光、增益、帧率、ROI、像素格式及通用 GenICam 风格特征通过 `ICamera` / `CameraLibMgr` 同名接口读写。失败返回 false，并通过 `lastError` / `lastErrorCode`（`enum class CameraErrorCode`）给出原因；管理器侧打开失败会写系统日志（含厂商键与序列号）。

## 5. 虚拟相机命名

| 含义 | 名称 |
|------|------|
| 工程 / DLL | VisionCamVirtual |
| 导出宏 | VisionCamVirtualExport.h / VISION_CAM_VIRTUAL_* |
| 文件源 | VirtualCamFileSource |
| 注册 | RegisterCamVirtual / registerCamVirtual |

旧名 VisionGrab / VisionGrabFile 已废弃，文档与工程勿再使用。

## 6. 与硬件台账的关系

方案设备台账中的相机由 `CamDeviceControl`（VisionCore）经 `CameraLibMgr` 打开与 `grabOne` 预览。采集工具 `camera.acquire` 同样经管理器设参取图；虚拟路径走 `VirtualCamFileSource`。
