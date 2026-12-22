/**
 * @file AddDeviceDlg.h
 * @brief 添加设备对话框（单页，图 6）
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_ADD_DEVICE_DLG_H
#define VISION_ADD_DEVICE_DLG_H

#include "HardwareDevice.h"
#include "VisionUiExport.h"
#include <QDialog>
#include <vector>

class QListWidget;
class QTableWidget;
class QLineEdit;
class QLabel;
class QPushButton;
class QCheckBox;
class QComboBox;
class QStackedWidget;

namespace HsCtrl { class HsImageWindow; }

namespace Vision {

class Session;
struct Solution;
class HardwareConfigStore;

class VISION_UI_API AddDeviceDlg : public QDialog {
    Q_OBJECT
public:
    AddDeviceDlg(Session* session, Solution* solution, HardwareConfigStore* store, QWidget* parent = 0);
    ObjectId addedId() const;

private slots:
    void onKindChanged();
    void onRefresh();
    void onSelectionChanged();
    void onManualToggled(bool on);
    void onBrowseFolder();
    void onBrowseFiles();
    void onTest();
    void onAcceptAdd();

private:
    void rebuildList();
    int selectedDiscoverIndex() const;

    Session* m_session;
    Solution* m_sol;
    HardwareConfigStore* m_store;
    DeviceKind m_kind;
    bool m_bImageSourceMode;
    QListWidget* m_kindList;
    QTableWidget* m_deviceTable;
    QCheckBox* m_ckManual;
    QWidget* m_manualHost;
    QLineEdit* m_edManualVendor;
    QLineEdit* m_edManualModel;
    QLineEdit* m_edManualSerial;
    QLineEdit* m_edManualAddress;
    QComboBox* m_cbPlcChannel;
    QLineEdit* m_edFolder;
    QLineEdit* m_edName;
    QLabel* m_info;
    QLabel* m_testResult;
    HsCtrl::HsImageWindow* m_testPreview;
    QPushButton* m_testBtn;
    QPushButton* m_addBtn;
    std::vector<DiscoveredDevice> m_discovered;
    ObjectId m_addedId;
};

}

#endif
