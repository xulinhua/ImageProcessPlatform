/**
 * @file AddDeviceDlg.cpp
 * @brief 添加设备对话框
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "AddDeviceDlg.h"
#include "HardwareConfigStore.h"
#include "HardwareRuntime.h"
#include "Solution.h"
#include "Session.h"
#include "QtConv.h"
#include "UiText.h"
#include "Theme.h"
#include "Translate.h"
#include "VpUtil.h"
#include <HsCtrl/HsImageWindow.h>
#include <QAbstractItemView>
#include <QBrush>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace Vision {

namespace {

void showHsImage(HsCtrl::HsImageWindow* win, const HsCommData::HsImage& img)
{
    if (!win || img.isNull() || !img.scanLine(0)) {
        return;
    }
    QString enc = QString::fromLatin1("mono8");
    if (img.encoding == HsCommData::PixelEncoding::EncodeBgr) {
        enc = QString::fromLatin1("bgr8");
    } else if (img.encoding == HsCommData::PixelEncoding::EncodeRgb) {
        enc = QString::fromLatin1("rgb8");
    } else if (img.encoding == HsCommData::PixelEncoding::EncodeBgra) {
        enc = QString::fromLatin1("bgra8");
    } else if (img.encoding == HsCommData::PixelEncoding::EncodeRgba) {
        enc = QString::fromLatin1("rgba8");
    }
    win->setImage(img.scanLine(0), img.width, img.height, img.stride, enc, img.frameId);
}

}

AddDeviceDlg::AddDeviceDlg(Session* session, Solution* solution, HardwareConfigStore* store, QWidget* parent)
    : QDialog(parent)
    , m_session(session)
    , m_sol(solution)
    , m_store(store)
    , m_kind(DeviceKind::DeviceCamera)
    , m_bImageSourceMode(false)
    , m_kindList(0)
    , m_deviceTable(0)
    , m_ckManual(0)
    , m_manualHost(0)
    , m_edManualVendor(0)
    , m_edManualModel(0)
    , m_edManualSerial(0)
    , m_edManualAddress(0)
    , m_cbPlcChannel(0)
    , m_edFolder(0)
    , m_edName(0)
    , m_info(0)
    , m_testResult(0)
    , m_testPreview(0)
    , m_testBtn(0)
    , m_addBtn(0)
{
    setWindowTitle(T("添加设备"));
    resize(820, 560);

    m_kindList = new QListWidget(this);
    m_kindList->addItem(T("相机"));
    m_kindList->addItem(T("光源"));
    m_kindList->addItem(T("IO / 运动控制卡"));
    m_kindList->addItem(T("PLC"));
    m_kindList->addItem(T("仿真图源"));
    m_kindList->setCurrentRow(0);
    m_kindList->setFixedWidth(140);

    m_deviceTable = new QTableWidget(this);
    m_deviceTable->setColumnCount(5);
    {
        QStringList h;
        h << T("厂商") << T("型号") << T("序列号") << T("接口") << T("已被登记");
        m_deviceTable->setHorizontalHeaderLabels(h);
    }
    m_deviceTable->horizontalHeader()->setStretchLastSection(true);
    m_deviceTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_deviceTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_deviceTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_deviceTable->verticalHeader()->setVisible(false);

    m_ckManual = new QCheckBox(T("手动填写…"), this);
    m_manualHost = new QWidget(this);
    QFormLayout* mf = new QFormLayout(m_manualHost);
    m_edManualVendor = new QLineEdit(m_manualHost);
    m_edManualModel = new QLineEdit(m_manualHost);
    m_edManualSerial = new QLineEdit(m_manualHost);
    m_edManualAddress = new QLineEdit(m_manualHost);
    mf->addRow(T("厂商"), m_edManualVendor);
    mf->addRow(T("型号"), m_edManualModel);
    mf->addRow(T("序列号"), m_edManualSerial);
    mf->addRow(T("地址/接口"), m_edManualAddress);
    m_manualHost->setVisible(false);

    m_cbPlcChannel = new QComboBox(this);
    m_cbPlcChannel->setVisible(false);
    m_edFolder = new QLineEdit(this);
    m_edFolder->setVisible(false);
    QPushButton* browseFolder = new QPushButton(T("选择文件夹…"), this);
    QPushButton* browseFiles = new QPushButton(T("选择图像…"), this);
    browseFolder->setObjectName(QLatin1String("browseFolder"));
    browseFiles->setObjectName(QLatin1String("browseFiles"));
    browseFolder->setVisible(false);
    browseFiles->setVisible(false);

    m_edName = new QLineEdit(this);
    m_info = new QLabel(this);
    m_info->setWordWrap(true);
    m_testResult = new QLabel(this);
    m_testPreview = new HsCtrl::HsImageWindow(this);
    m_testPreview->setMinimumHeight(160);
    m_testPreview->setWindowMode(HsCtrl::WindowMode::WindowRuntime);
    m_testBtn = new QPushButton(T("测试连接"), this);
    m_addBtn = new QPushButton(T("添加"), this);
    QPushButton* cancelBtn = new QPushButton(T("取消"), this);

    QHBoxLayout* folderLay = new QHBoxLayout();
    folderLay->addWidget(m_edFolder, 1);
    folderLay->addWidget(browseFolder);
    folderLay->addWidget(browseFiles);

    QVBoxLayout* mid = new QVBoxLayout();
    mid->addWidget(new QLabel(T("发现的设备"), this));
    mid->addWidget(m_deviceTable, 1);
    mid->addWidget(m_ckManual);
    mid->addWidget(m_manualHost);
    mid->addWidget(new QLabel(T("PLC 通信通道"), this));
    mid->addWidget(m_cbPlcChannel);
    mid->addLayout(folderLay);
    mid->addWidget(new QLabel(T("显示名称"), this));
    mid->addWidget(m_edName);
    mid->addWidget(m_info);

    QVBoxLayout* right = new QVBoxLayout();
    right->addWidget(m_testPreview, 1);
    right->addWidget(m_testResult);
    QHBoxLayout* btns = new QHBoxLayout();
    btns->addWidget(m_testBtn);
    btns->addStretch(1);
    btns->addWidget(cancelBtn);
    btns->addWidget(m_addBtn);
    right->addLayout(btns);

    QHBoxLayout* root = new QHBoxLayout(this);
    root->addWidget(m_kindList);
    root->addLayout(mid, 2);
    root->addLayout(right, 2);

    connect(m_kindList, SIGNAL(currentRowChanged(int)), this, SLOT(onKindChanged()));
    connect(m_deviceTable, SIGNAL(itemSelectionChanged()), this, SLOT(onSelectionChanged()));
    connect(m_ckManual, SIGNAL(toggled(bool)), this, SLOT(onManualToggled(bool)));
    connect(browseFolder, SIGNAL(clicked()), this, SLOT(onBrowseFolder()));
    connect(browseFiles, SIGNAL(clicked()), this, SLOT(onBrowseFiles()));
    connect(m_testBtn, SIGNAL(clicked()), this, SLOT(onTest()));
    connect(m_addBtn, SIGNAL(clicked()), this, SLOT(onAcceptAdd()));
    connect(cancelBtn, SIGNAL(clicked()), this, SLOT(reject()));

    onKindChanged();
}

ObjectId AddDeviceDlg::addedId() const
{
    return m_addedId;
}

void AddDeviceDlg::onKindChanged()
{
    const int row = m_kindList->currentRow();
    m_bImageSourceMode = (row == 4);
    if (row == 0) m_kind = DeviceKind::DeviceCamera;
    else if (row == 1) m_kind = DeviceKind::DeviceLight;
    else if (row == 2) m_kind = DeviceKind::DeviceControlCard;
    else if (row == 3) m_kind = DeviceKind::DevicePlc;
    else m_kind = DeviceKind::DeviceFolder;

    m_cbPlcChannel->setVisible(m_kind == DeviceKind::DevicePlc);
    m_edFolder->setVisible(m_bImageSourceMode);
    QPushButton* browseFolder = findChild<QPushButton*>(QLatin1String("browseFolder"));
    QPushButton* browseFiles = findChild<QPushButton*>(QLatin1String("browseFiles"));
    if (browseFolder) browseFolder->setVisible(m_bImageSourceMode);
    if (browseFiles) browseFiles->setVisible(m_bImageSourceMode);
    m_ckManual->setVisible(m_kind == DeviceKind::DeviceCamera || m_kind == DeviceKind::DeviceLight
        || m_kind == DeviceKind::DeviceControlCard);
    if (!m_ckManual->isVisible()) {
        m_ckManual->setChecked(false);
        m_manualHost->setVisible(false);
    }
    if (m_kind == DeviceKind::DevicePlc && m_sol) {
        m_cbPlcChannel->clear();
        m_cbPlcChannel->addItem(T("（无）"), QString());
        for (size_t i = 0; i < m_sol->commChannels.size(); ++i) {
            const CommChannel& ch = m_sol->commChannels[i];
            m_cbPlcChannel->addItem(qs(ch.name), qs(ch.id));
        }
    }
    onRefresh();
}

void AddDeviceDlg::onRefresh()
{
    rebuildList();
}

void AddDeviceDlg::rebuildList()
{
    m_deviceTable->setRowCount(0);
    m_discovered.clear();
    if (m_bImageSourceMode) {
        m_discovered = HardwareRuntime::instance().discoverImageSources();
    } else if (m_kind == DeviceKind::DeviceCamera) {
        m_discovered = HardwareRuntime::instance().discover(m_kind);
    }
    for (size_t i = 0; i < m_discovered.size(); ++i) {
        const DiscoveredDevice& d = m_discovered[i];
        const int r = m_deviceTable->rowCount();
        m_deviceTable->insertRow(r);
        m_deviceTable->setItem(r, 0, new QTableWidgetItem(qs(d.vendor)));
        m_deviceTable->setItem(r, 1, new QTableWidgetItem(qs(d.model)));
        m_deviceTable->setItem(r, 2, new QTableWidgetItem(qs(d.serialNumber)));
        m_deviceTable->setItem(r, 3, new QTableWidgetItem(qs(deviceTransportTitle(d.transport))));
        const bool registered = !d.alreadyRegisteredId.toString().empty();
        QTableWidgetItem* reg = new QTableWidgetItem(registered ? T("是") : T("否"));
        m_deviceTable->setItem(r, 4, reg);
        for (int c = 0; c < 5; ++c) {
            QTableWidgetItem* it = m_deviceTable->item(r, c);
            if (!it) continue;
            it->setData(Qt::UserRole, static_cast<int>(i));
            if (registered) {
                it->setFlags(it->flags() & ~Qt::ItemIsSelectable & ~Qt::ItemIsEnabled);
                it->setForeground(QBrush(QColor(160, 160, 160)));
            }
        }
    }
    m_testBtn->setEnabled(m_kind == DeviceKind::DeviceCamera && !m_bImageSourceMode);
    onSelectionChanged();
}

int AddDeviceDlg::selectedDiscoverIndex() const
{
    QList<QTableWidgetItem*> items = m_deviceTable->selectedItems();
    if (items.isEmpty()) {
        return -1;
    }
    return items.first()->data(Qt::UserRole).toInt();
}

void AddDeviceDlg::onSelectionChanged()
{
    const int ix = selectedDiscoverIndex();
    if (ix < 0 || ix >= static_cast<int>(m_discovered.size())) {
        return;
    }
    const DiscoveredDevice& d = m_discovered[static_cast<size_t>(ix)];
    if (m_edName->text().trimmed().isEmpty()) {
        m_edName->setText(qs(d.title.empty() ? d.model : d.title));
    }
    m_info->setText(qs(d.vendor) + QLatin1String(" / ") + qs(d.model) + QLatin1String(" / ") + qs(d.serialNumber));
}

void AddDeviceDlg::onManualToggled(bool on)
{
    m_manualHost->setVisible(on);
}

void AddDeviceDlg::onBrowseFolder()
{
    const QString p = QFileDialog::getExistingDirectory(this, T("选择图像文件夹"));
    if (!p.isEmpty()) {
        m_edFolder->setText(p);
        if (m_edName->text().trimmed().isEmpty()) {
            m_edName->setText(QFileInfo(p).fileName());
        }
    }
}

void AddDeviceDlg::onBrowseFiles()
{
    const QStringList files = QFileDialog::getOpenFileNames(this, T("选择图像"), QString(),
        T("图像 (*.png *.bmp *.jpg *.jpeg *.tif);;所有文件 (*.*)"));
    if (files.isEmpty()) {
        return;
    }
    m_edFolder->setText(files.join(QLatin1Char(';')));
    if (m_edName->text().trimmed().isEmpty()) {
        m_edName->setText(T("图像列表"));
    }
}

void AddDeviceDlg::onTest()
{
    // 测试不得改写方案，也不得关掉他人正在使用的共享相机（C1）
    if (m_kind != DeviceKind::DeviceCamera || m_bImageSourceMode) {
        return;
    }
    std::string vendor;
    std::string serial;
    if (m_ckManual->isChecked()) {
        vendor = ss(m_edManualVendor->text().trimmed());
        serial = ss(m_edManualSerial->text().trimmed());
    } else {
        const int ix = selectedDiscoverIndex();
        if (ix < 0 || ix >= static_cast<int>(m_discovered.size())) {
            QMessageBox::information(this, T("测试"), T("请先选择一台未登记的相机。"));
            return;
        }
        const DiscoveredDevice& d = m_discovered[static_cast<size_t>(ix)];
        if (!d.alreadyRegisteredId.toString().empty()) {
            QMessageBox::information(this, T("测试"), T("该相机已登记，请在硬件管理中测试。"));
            return;
        }
        vendor = d.vendor;
        serial = d.serialNumber;
    }
    std::string err;
    const HsCommData::HsImage img = HardwareRuntime::instance().testGrab(vendor, serial, 3000, &err);
    if (img.isNull()) {
        m_testResult->setText(qs(err.empty() ? Translate::tr("采图失败") : err));
        return;
    }
    showHsImage(m_testPreview, img);
    m_testResult->setText(T("测试成功"));
}

void AddDeviceDlg::onAcceptAdd()
{
    const QString name = m_edName->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, T("添加"), T("请填写显示名称"));
        return;
    }
    std::string err;
    if (m_bImageSourceMode) {
        ImageSourceConfig src;
        src.id = ObjectId::create();
        src.name = ss(name);
        const QString path = m_edFolder->text().trimmed();
        if (path.contains(QLatin1Char(';'))) {
            src.sourceKind = ImageSourceKind::SourceFileList;
            const QStringList parts = path.split(QLatin1Char(';'));
            for (int i = 0; i < parts.size(); ++i) {
                const QString one = parts.at(i).trimmed();
                if (!one.isEmpty()) {
                    src.files.push_back(ss(one));
                }
            }
        } else {
            src.sourceKind = ImageSourceKind::SourceFolder;
            src.folder = ss(path);
        }
        if (!m_store->addImageSource(src, &err)) {
            QMessageBox::warning(this, T("添加"), qs(err));
            return;
        }
        m_addedId = src.id;
        accept();
        return;
    }

    HardwareDevice device;
    device.id = ObjectId::create();
    device.name = ss(name);
    device.kind = m_kind;
    device.enabled = true;
    device.autoConnect = true;

    if (m_ckManual->isChecked()) {
        device.identity.vendor = ss(m_edManualVendor->text().trimmed());
        device.identity.model = ss(m_edManualModel->text().trimmed());
        device.identity.serialNumber = ss(m_edManualSerial->text().trimmed());
        device.identity.address = ss(m_edManualAddress->text().trimmed());
        if (m_kind == DeviceKind::DeviceCamera) {
            device.cameraBackend = CameraBackend::CameraBackendSdk;
            device.driverId = device.identity.vendor.empty()
                ? std::string() : (std::string("cam.") + device.identity.vendor);
        }
    } else if (m_kind == DeviceKind::DeviceCamera) {
        const int ix = selectedDiscoverIndex();
        if (ix < 0 || ix >= static_cast<int>(m_discovered.size())) {
            QMessageBox::warning(this, T("添加"), T("请选择一台相机，或勾选手动填写。"));
            return;
        }
        const DiscoveredDevice& d = m_discovered[static_cast<size_t>(ix)];
        if (!d.alreadyRegisteredId.toString().empty()) {
            QMessageBox::warning(this, T("添加"), T("该相机已被登记。"));
            return;
        }
        device.defaultParams = d.params;
        device.identity.vendor = d.vendor;
        device.identity.model = d.model;
        device.identity.serialNumber = d.serialNumber;
        device.identity.transport = d.transport;
        device.driverId = d.driverId;
        device.cameraBackend = CameraBackend::CameraBackendSdk;
        device.syncSettingsFromParams();
    } else if (m_kind == DeviceKind::DevicePlc) {
        device.plcSettings.commChannelId = ss(m_cbPlcChannel->currentData().toString());
        device.plcSettings.slaveId = 1;
    }

    device.syncParamsFromSettings();
    if (!m_store->addDevice(device, &err)) {
        QMessageBox::warning(this, T("添加"), qs(err));
        return;
    }
    m_addedId = device.id;
    accept();
}

}

#include "moc_AddDeviceDlg.cpp"
