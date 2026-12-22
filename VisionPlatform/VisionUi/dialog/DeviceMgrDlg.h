/**
 * @file DeviceMgrDlg.h
 * @brief 设备管理：相机/控制卡/PLC 三类；每类含遍历与管理
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_DEVICEMANAGERDIALOG_H
#define VISION_DEVICEMANAGERDIALOG_H
#include "VisionUiExport.h"

#include "HardwareDevice.h"
#include "HardwareRuntime.h"
#include <QDialog>
#include <QHash>
#include <QString>

class QTreeWidget;
class QTreeWidgetItem;
class QLabel;
class QPushButton;
class QLineEdit;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QSpinBox;
class QScrollArea;
class QStackedWidget;
class QTimer;
class QVBoxLayout;
class QToolButton;
class QListWidget;
class QWidget;
class QHBoxLayout;

namespace HsCtrl { class HsImageWindow; }
namespace HsCommData { class HsImage; }

namespace Vision {

class Session;
struct Solution;
class HardwareConfigStore;

/**
 * @class DeviceMgrDlg
 * @brief V1.3 硬件管理主窗口
 */
class VISION_UI_API DeviceMgrDlg : public QDialog, public IDeviceStateListener {
    Q_OBJECT
public:
    DeviceMgrDlg(Session* session, Solution* solution, QWidget* parent = 0);
    ~DeviceMgrDlg();

    void onDeviceStateChanged(const ObjectId& id, DeviceState state);

signals:
    void openDeviceRequested(const QString& deviceId);

private slots:
    void onAddDevice();
    void onRefreshDiscover();
    void onConnectAll();
    void onDisconnectAll();
    void onOpenCommMgr();
    void onImportDevices();
    void onExportDevices();
    void onImagePrev();
    void onImageNext();
    void onTreeSelectionChanged();
    void onTreeContextMenu(const QPoint& pos);
    void onConnect();
    void onDisconnect();
    void onGrabOne();
    void onStartPreview();
    void onStopPreview();
    void onSoftTrigger();
    void onApplyToCamera();
    void onReadBackCamera();
    void onSaveDeviceDefaults();
    void onSaveImageSource();
    void onSaveGeneric();
    void onRestoreGeneric();
    void onPreviewTick();
    void onFilterChanged(const QString& text);
    void onPropFilterChanged(const QString& text);
    void onPropSectionToggled(bool on);
    void onCopyDevice();
    void onRename();
    void onDelete();
    void onShowReferences();
    void onBrowseFolder();
    void onPlcReadRegister();
    void onFitWindow();
    void onZoomComboChanged(int index);
    void onVendorFeatureGet();
    void onVendorFeatureSet();

private:
    enum class SelKind {
        SelNone = 0,
        SelDevice,
        SelImageSource
    };

    void rebuildTree();
    void refreshStatusBar();
    void showSelection();
    void clearPropertyEditors();
    void buildCameraProperties(HardwareDevice* d);
    void buildPlcProperties(HardwareDevice* d);
    void buildLightProperties(HardwareDevice* d);
    void buildIoProperties(HardwareDevice* d);
    void buildImageSourceProperties(ImageSourceConfig* s);
    void updateActionButtons();
    void updateBottomButtons();
    void showImageSourceFrame();
    void applyCameraEditorsToDevice(HardwareDevice* d);
    void applyImageSourceEditors(ImageSourceConfig* s);
    void updatePreviewHud(int width, int height, qint64 frameId, const QString& pixelFormat,
                          bool imageSource, const QString& fileName);
    void refreshDirectoryList(ImageSourceConfig* s);
    QWidget* addCollapsibleSection(const QString& title, const QString& rightText, bool expanded);
    void applyPropFilter();
    ObjectId currentId() const;
    SelKind currentSelKind() const;
    QTreeWidgetItem* findTreeItem(const ObjectId& id) const;

    Session* m_session;
    Solution* m_sol;
    HardwareConfigStore* m_store;

    QTreeWidget* m_tree;
    QLineEdit* m_treeFilter;
    QLabel* m_workTitle;
    QLabel* m_workSub;
    QStackedWidget* m_workStack;
    HsCtrl::HsImageWindow* m_preview;
    QWidget* m_statusPane;
    QLabel* m_statusBody;
    QWidget* m_plcTestHost;
    QLineEdit* m_edPlcRegAddr;
    QPushButton* m_btnPlcRead;
    QLabel* m_lblPlcResult;
    QPushButton* m_btnConnect;
    QPushButton* m_btnDisconnect;
    QPushButton* m_btnGrabOne;
    QPushButton* m_btnPreview;
    QPushButton* m_btnStop;
    QPushButton* m_btnSoftTrigger;
    QComboBox* m_cbZoom;
    QPushButton* m_btnFit;
    QWidget* m_propHost;
    QVBoxLayout* m_propLay;
    QLineEdit* m_propFilter;
    QLabel* m_statusBar;
    QTimer* m_previewTimer;
    QWidget* m_camBtnRow;
    QWidget* m_genericBtnRow;
    QPushButton* m_btnApplyCam;
    QPushButton* m_btnReadCam;
    QPushButton* m_btnSaveCam;
    QPushButton* m_btnSaveGeneric;
    QPushButton* m_btnRestoreGeneric;
    QHash<QObject*, QWidget*> m_sectionBodies;
    QHash<QObject*, QString> m_sectionTitles;

    QLineEdit* m_edName;
    QCheckBox* m_ckAutoConnect;
    QCheckBox* m_ckReconnect;
    QSpinBox* m_spReconnectMs;
    QDoubleSpinBox* m_spExposure;
    QDoubleSpinBox* m_spGain;
    QComboBox* m_cbTrigger;
    QLineEdit* m_edTriggerSource;
    QDoubleSpinBox* m_spTriggerDelay;
    QLineEdit* m_edPixelFormat;
    QSpinBox* m_spRoiX;
    QSpinBox* m_spRoiY;
    QSpinBox* m_spRoiW;
    QSpinBox* m_spRoiH;
    QDoubleSpinBox* m_spFrameRate;
    QComboBox* m_cbCommChannel;
    QSpinBox* m_spSlaveId;
    QLineEdit* m_edFolder;
    QCheckBox* m_ckLoop;
    QComboBox* m_cbSort;
    QPushButton* m_btnBrowseFolder;
    QListWidget* m_dirList;
    QLineEdit* m_edVendorName;
    QComboBox* m_cbVendorType;
    QLineEdit* m_edVendorValue;

    ObjectId m_selId;
    SelKind m_selKind;
    bool m_updatingUi;
    int m_nImageFrame;
    qint64 m_hudFrameCount;
    QString m_hudPixelFormat;
};

}

#endif
