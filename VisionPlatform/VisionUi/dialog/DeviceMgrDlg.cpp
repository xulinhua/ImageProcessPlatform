/**
 * @file DeviceMgrDlg.cpp
 * @brief 实现设备管理：相机/控制卡/PLC 三类；每类含遍历与管理
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "DeviceMgrDlg.h"
#include "AddDeviceDlg.h"
#include <HsCtrl/HsImageWindowTypes.h>
#include <QDir>
#include <QElapsedTimer>
#include <QHash>
#include <QToolButton>
#include <QListWidget>
#include <QFile>
#include <QFileDialog>
#include "Modbus.h"
#include "CommMgr.h"
#include "VisionCfgMgr.h"
#include "CommMgrDlg.h"
#include "HardwareConfigStore.h"
#include "HardwareRuntime.h"
#include "Solution.h"
#include "QtConv.h"
#include "VpUtil.h"
#include "Session.h"
#include "Theme.h"
#include "UiText.h"
#include "Perm.h"
#include "VirtualCamFileSource.h"
#include <HsCtrl/HsImageWindow.h>
#include <HsCommData/HsImage.h>
#include <QColor>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSizePolicy>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

namespace Vision {

namespace {

QTreeWidgetItem* makeGroupItem(QTreeWidget* tree, const QString& title, int count)
{
    QTreeWidgetItem* g = new QTreeWidgetItem(tree);
    g->setText(0, title + QString::fromLatin1("  ") + QString::number(count));
    g->setFlags(Qt::ItemIsEnabled);
    g->setData(0, Qt::UserRole + 1, QString::fromLatin1("group"));
    return g;
}

QString stateColor(DeviceState st)
{
    if (st == DeviceState::StateConnected || st == DeviceState::StateGrabbing) {
        return QString::fromLatin1("#1a7f37");
    }
    if (st == DeviceState::StateLost || st == DeviceState::StateFault) {
        return QString::fromLatin1("#c62828");
    }
    return QString::fromLatin1("#9aa3af");
}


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

} // namespace

DeviceMgrDlg::DeviceMgrDlg(Session* session, Solution* solution, QWidget* parent)
    : QDialog(parent)
    , m_session(session)
    , m_sol(solution)
    , m_store(new HardwareConfigStore(solution))
    , m_propLay(0)
    , m_edName(0)
    , m_ckAutoConnect(0)
    , m_ckReconnect(0)
    , m_spReconnectMs(0)
    , m_spExposure(0)
    , m_spGain(0)
    , m_cbTrigger(0)
    , m_edTriggerSource(0)
    , m_spTriggerDelay(0)
    , m_edPixelFormat(0)
    , m_spRoiX(0)
    , m_spRoiY(0)
    , m_spRoiW(0)
    , m_spRoiH(0)
    , m_spFrameRate(0)
    , m_cbCommChannel(0)
    , m_spSlaveId(0)
    , m_edFolder(0)
    , m_ckLoop(0)
    , m_cbSort(0)
    , m_btnBrowseFolder(0)
    , m_dirList(0)
    , m_edVendorName(0)
    , m_cbVendorType(0)
    , m_edVendorValue(0)
    , m_plcTestHost(0)
    , m_edPlcRegAddr(0)
    , m_btnPlcRead(0)
    , m_lblPlcResult(0)
    , m_cbZoom(0)
    , m_btnFit(0)
    , m_propFilter(0)
    , m_camBtnRow(0)
    , m_genericBtnRow(0)
    , m_btnApplyCam(0)
    , m_btnReadCam(0)
    , m_btnSaveCam(0)
    , m_btnSaveGeneric(0)
    , m_btnRestoreGeneric(0)
    , m_selKind(SelKind::SelNone)
    , m_updatingUi(false)
    , m_nImageFrame(0)
    , m_hudFrameCount(0)
{
    setWindowTitle(T("硬件管理"));
    setModal(false);
    setWindowFlags((windowFlags() & ~Qt::WindowContextHelpButtonHint) | Qt::Window);
    resize(1280, 760);
    enableDialogResize(this);
    HardwareRuntime::instance().bindSolution(m_sol);
    HardwareRuntime::instance().addStateListener(this);

    QPushButton* addBtn = new QPushButton(T("添加设备"), this);
    QPushButton* refreshBtn = new QPushButton(T("刷新发现"), this);
    QPushButton* connAllBtn = new QPushButton(T("全部连接"), this);
    QPushButton* discAllBtn = new QPushButton(T("全部断开"), this);
    QPushButton* importBtn = new QPushButton(T("导入…"), this);
    QPushButton* exportBtn = new QPushButton(T("导出…"), this);
    QPushButton* commBtn = new QPushButton(T("通信管理…"), this);
    const bool can = session->has(Perm::PermEditDevice);
    addBtn->setEnabled(can);
    connAllBtn->setEnabled(can);
    discAllBtn->setEnabled(can);
    importBtn->setEnabled(can);
    exportBtn->setEnabled(can);
    connect(addBtn, SIGNAL(clicked()), this, SLOT(onAddDevice()));
    connect(refreshBtn, SIGNAL(clicked()), this, SLOT(onRefreshDiscover()));
    connect(connAllBtn, SIGNAL(clicked()), this, SLOT(onConnectAll()));
    connect(discAllBtn, SIGNAL(clicked()), this, SLOT(onDisconnectAll()));
    connect(importBtn, SIGNAL(clicked()), this, SLOT(onImportDevices()));
    connect(exportBtn, SIGNAL(clicked()), this, SLOT(onExportDevices()));
    connect(commBtn, SIGNAL(clicked()), this, SLOT(onOpenCommMgr()));

    QHBoxLayout* toolLay = new QHBoxLayout();
    toolLay->addWidget(addBtn);
    toolLay->addWidget(refreshBtn);
    toolLay->addWidget(connAllBtn);
    toolLay->addWidget(discAllBtn);
    toolLay->addWidget(importBtn);
    toolLay->addWidget(exportBtn);
    toolLay->addSpacing(12);
    toolLay->addWidget(commBtn);
    toolLay->addStretch(1);

    m_treeFilter = new QLineEdit(this);
    m_treeFilter->setPlaceholderText(T("筛选设备"));
    connect(m_treeFilter, SIGNAL(textChanged(QString)), this, SLOT(onFilterChanged(QString)));
    m_tree = new QTreeWidget(this);
    m_tree->setHeaderHidden(true);
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tree, SIGNAL(itemSelectionChanged()), this, SLOT(onTreeSelectionChanged()));
    connect(m_tree, SIGNAL(customContextMenuRequested(QPoint)), this, SLOT(onTreeContextMenu(QPoint)));
    QVBoxLayout* leftLay = new QVBoxLayout();
    leftLay->addWidget(m_treeFilter);
    leftLay->addWidget(m_tree, 1);
    QWidget* left = new QWidget(this);
    left->setLayout(leftLay);
    left->setFixedWidth(240);

    m_workTitle = new QLabel(this);
    m_workTitle->setObjectName(QLatin1String("section"));
    m_workSub = new QLabel(this);
    m_preview = new HsCtrl::HsImageWindow(this);
    m_preview->setWindowMode(HsCtrl::WindowMode::WindowRuntime);
    m_preview->setDrawTool(HsCtrl::DrawTool::ToolBrowse);
    m_preview->setMinimumHeight(420);
    m_statusPane = new QWidget(this);
    m_statusBody = new QLabel(m_statusPane);
    m_statusBody->setWordWrap(true);
    m_plcTestHost = new QWidget(m_statusPane);
    QFormLayout* plcForm = new QFormLayout(m_plcTestHost);
    m_edPlcRegAddr = new QLineEdit(m_plcTestHost);
    m_edPlcRegAddr->setText(QString::fromLatin1("0"));
    m_btnPlcRead = new QPushButton(T("读一个寄存器"), m_plcTestHost);
    m_lblPlcResult = new QLabel(m_plcTestHost);
    m_lblPlcResult->setWordWrap(true);
    plcForm->addRow(T("寄存器地址"), m_edPlcRegAddr);
    plcForm->addRow(m_btnPlcRead);
    plcForm->addRow(T("结果"), m_lblPlcResult);
    connect(m_btnPlcRead, SIGNAL(clicked()), this, SLOT(onPlcReadRegister()));
    QVBoxLayout* statusLay = new QVBoxLayout(m_statusPane);
    statusLay->addWidget(m_statusBody);
    statusLay->addWidget(m_plcTestHost);
    statusLay->addStretch(1);
    m_workStack = new QStackedWidget(this);
    m_workStack->addWidget(m_preview);
    m_workStack->addWidget(m_statusPane);

    m_btnConnect = new QPushButton(T("连接"), this);
    m_btnDisconnect = new QPushButton(T("断开"), this);
    m_btnGrabOne = new QPushButton(T("采一帧"), this);
    m_btnPreview = new QPushButton(T("连续预览"), this);
    m_btnStop = new QPushButton(T("停止"), this);
    m_btnSoftTrigger = new QPushButton(T("软触发"), this);
    connect(m_btnConnect, SIGNAL(clicked()), this, SLOT(onConnect()));
    connect(m_btnDisconnect, SIGNAL(clicked()), this, SLOT(onDisconnect()));
    connect(m_btnGrabOne, SIGNAL(clicked()), this, SLOT(onGrabOne()));
    connect(m_btnPreview, SIGNAL(clicked()), this, SLOT(onStartPreview()));
    connect(m_btnStop, SIGNAL(clicked()), this, SLOT(onStopPreview()));
    connect(m_btnSoftTrigger, SIGNAL(clicked()), this, SLOT(onSoftTrigger()));
    QHBoxLayout* actLay = new QHBoxLayout();
    actLay->addWidget(m_btnConnect);
    actLay->addWidget(m_btnDisconnect);
    actLay->addWidget(m_btnGrabOne);
    actLay->addWidget(m_btnPreview);
    actLay->addWidget(m_btnStop);
    actLay->addWidget(m_btnSoftTrigger);
    actLay->addStretch(1);
    m_btnFit = new QPushButton(T("适应窗口"), this);
    m_cbZoom = new QComboBox(this);
    m_cbZoom->addItem(QString::fromLatin1("25%"), 0.25);
    m_cbZoom->addItem(QString::fromLatin1("50%"), 0.5);
    m_cbZoom->addItem(QString::fromLatin1("100%"), 1.0);
    m_cbZoom->addItem(QString::fromLatin1("200%"), 2.0);
    m_cbZoom->setCurrentIndex(2);
    connect(m_btnFit, SIGNAL(clicked()), this, SLOT(onFitWindow()));
    connect(m_cbZoom, SIGNAL(currentIndexChanged(int)), this, SLOT(onZoomComboChanged(int)));
    actLay->addWidget(m_btnFit);
    actLay->addWidget(m_cbZoom);

    QVBoxLayout* midLay = new QVBoxLayout();
    midLay->addWidget(m_workTitle);
    midLay->addWidget(m_workSub);
    midLay->addWidget(m_workStack, 1);
    midLay->addLayout(actLay);
    QWidget* mid = new QWidget(this);
    mid->setLayout(midLay);

    m_propHost = new QWidget(this);
    m_propLay = new QVBoxLayout(m_propHost);
    m_propLay->setContentsMargins(0, 0, 0, 0);
    m_propLay->addStretch(1);
    QScrollArea* propScroll = new QScrollArea(this);
    propScroll->setWidgetResizable(true);
    propScroll->setWidget(m_propHost);
    propScroll->setFixedWidth(380);
    QVBoxLayout* rightLay = new QVBoxLayout();
    QLabel* propTitle = new QLabel(T("属性"), this);
    propTitle->setObjectName(QLatin1String("section"));
    m_propFilter = new QLineEdit(this);
    m_propFilter->setPlaceholderText(T("过滤属性"));
    connect(m_propFilter, SIGNAL(textChanged(QString)), this, SLOT(onPropFilterChanged(QString)));
    rightLay->addWidget(propTitle);
    rightLay->addWidget(m_propFilter);
    rightLay->addWidget(propScroll, 1);
    m_camBtnRow = new QWidget(this);
    QHBoxLayout* propAct = new QHBoxLayout(m_camBtnRow);
    propAct->setContentsMargins(0, 0, 0, 0);
    m_btnApplyCam = new QPushButton(T("应用到相机"), m_camBtnRow);
    m_btnReadCam = new QPushButton(T("从相机回读"), m_camBtnRow);
    m_btnSaveCam = new QPushButton(T("保存为设备默认值"), m_camBtnRow);
    connect(m_btnApplyCam, SIGNAL(clicked()), this, SLOT(onApplyToCamera()));
    connect(m_btnReadCam, SIGNAL(clicked()), this, SLOT(onReadBackCamera()));
    connect(m_btnSaveCam, SIGNAL(clicked()), this, SLOT(onSaveDeviceDefaults()));
    propAct->addWidget(m_btnApplyCam);
    propAct->addWidget(m_btnReadCam);
    propAct->addWidget(m_btnSaveCam);
    m_genericBtnRow = new QWidget(this);
    QHBoxLayout* genAct = new QHBoxLayout(m_genericBtnRow);
    genAct->setContentsMargins(0, 0, 0, 0);
    m_btnSaveGeneric = new QPushButton(T("保存"), m_genericBtnRow);
    m_btnRestoreGeneric = new QPushButton(T("还原"), m_genericBtnRow);
    connect(m_btnSaveGeneric, SIGNAL(clicked()), this, SLOT(onSaveGeneric()));
    connect(m_btnRestoreGeneric, SIGNAL(clicked()), this, SLOT(onRestoreGeneric()));
    genAct->addWidget(m_btnSaveGeneric);
    genAct->addWidget(m_btnRestoreGeneric);
    genAct->addStretch(1);
    rightLay->addWidget(m_camBtnRow);
    rightLay->addWidget(m_genericBtnRow);
    QWidget* right = new QWidget(this);
    right->setLayout(rightLay);

    QHBoxLayout* body = new QHBoxLayout();
    body->addWidget(left);
    body->addWidget(mid, 1);
    body->addWidget(right);

    m_statusBar = new QLabel(this);
    m_previewTimer = new QTimer(this);
    m_previewTimer->setInterval(50);
    connect(m_previewTimer, SIGNAL(timeout()), this, SLOT(onPreviewTick()));

    QVBoxLayout* root = new QVBoxLayout(this);
    prependFramelessTitleBar(this, root, windowTitle());
    QVBoxLayout* lay = framelessDialogContentLayout(this, root);
    lay->addLayout(toolLay);
    lay->addLayout(body, 1);
    lay->addWidget(m_statusBar);

    rebuildTree();
    refreshStatusBar();
    updateActionButtons();
}

DeviceMgrDlg::~DeviceMgrDlg()
{
    HardwareRuntime::instance().removeStateListener(this);
    delete m_store;
    m_store = 0;
}

void DeviceMgrDlg::onDeviceStateChanged(const ObjectId& id, DeviceState)
{
    if (id == m_selId) {
        updateActionButtons();
    }
    rebuildTree();
    refreshStatusBar();
}

void DeviceMgrDlg::rebuildTree()
{
    const QString filter = m_treeFilter ? m_treeFilter->text().trimmed() : QString();
    const ObjectId keep = m_selId;
    m_tree->clear();
    int camN = 0, lightN = 0, ioN = 0, plcN = 0;
    for (size_t i = 0; i < m_sol->inventory.size(); ++i) {
        const DeviceKind k = m_sol->inventory[i].kind;
        if (k == DeviceKind::DeviceCamera) ++camN;
        else if (k == DeviceKind::DeviceLight) ++lightN;
        else if (k == DeviceKind::DeviceControlCard) ++ioN;
        else if (k == DeviceKind::DevicePlc) ++plcN;
    }
    QTreeWidgetItem* gCam = makeGroupItem(m_tree, T("相机"), camN);
    QTreeWidgetItem* gLight = makeGroupItem(m_tree, T("光源"), lightN);
    QTreeWidgetItem* gIo = makeGroupItem(m_tree, T("IO / 运动控制卡"), ioN);
    QTreeWidgetItem* gPlc = makeGroupItem(m_tree, T("PLC"), plcN);
    QTreeWidgetItem* gSim = makeGroupItem(m_tree, T("仿真图源"), static_cast<int>(m_sol->imageSources.size()));

    for (size_t i = 0; i < m_sol->inventory.size(); ++i) {
        const HardwareDevice& d = m_sol->inventory[i];
        if (!filter.isEmpty() && !qs(d.name).contains(filter, Qt::CaseInsensitive)) continue;
        QTreeWidgetItem* parent = 0;
        if (d.kind == DeviceKind::DeviceCamera) parent = gCam;
        else if (d.kind == DeviceKind::DeviceLight) parent = gLight;
        else if (d.kind == DeviceKind::DeviceControlCard) parent = gIo;
        else if (d.kind == DeviceKind::DevicePlc) parent = gPlc;
        else continue;
        const DeviceRuntimeState st = HardwareRuntime::instance().state(d.id);
        QTreeWidgetItem* it = new QTreeWidgetItem(parent);
        const QString dot = QString(QChar(0x25CF)) + QLatin1Char(' ');
        it->setText(0, dot + qs(d.name) + QLatin1String("  ") + qs(deviceStateTitle(st.state)));
        it->setData(0, Qt::UserRole, qs(d.id));
        it->setData(0, Qt::UserRole + 1, QString::fromLatin1("device"));
        it->setForeground(0, QColor(stateColor(st.state)));
    }
    if (camN == 0) { QTreeWidgetItem* e = new QTreeWidgetItem(gCam); e->setText(0, T("（无）")); e->setFlags(Qt::NoItemFlags); }
    if (lightN == 0) { QTreeWidgetItem* e = new QTreeWidgetItem(gLight); e->setText(0, T("（无）")); e->setFlags(Qt::NoItemFlags); }
    if (ioN == 0) { QTreeWidgetItem* e = new QTreeWidgetItem(gIo); e->setText(0, T("（无）")); e->setFlags(Qt::NoItemFlags); }
    if (plcN == 0) { QTreeWidgetItem* e = new QTreeWidgetItem(gPlc); e->setText(0, T("（无）")); e->setFlags(Qt::NoItemFlags); }

    for (size_t i = 0; i < m_sol->imageSources.size(); ++i) {
        const ImageSourceConfig& s = m_sol->imageSources[i];
        if (!filter.isEmpty() && !qs(s.name).contains(filter, Qt::CaseInsensitive)) continue;
        QTreeWidgetItem* it = new QTreeWidgetItem(gSim);
        const QString extra = (s.sourceKind == ImageSourceKind::SourceFileList)
            ? (QString::number(static_cast<int>(s.files.size())) + T(" 张"))
            : T("文件夹");
        it->setText(0, qs(s.name) + QLatin1String("  ") + extra);
        it->setData(0, Qt::UserRole, qs(s.id));
        it->setData(0, Qt::UserRole + 1, QString::fromLatin1("image"));
        it->setForeground(0, QColor(QLatin1String("#1f6feb")));
    }
    if (m_sol->imageSources.empty()) {
        QTreeWidgetItem* e = new QTreeWidgetItem(gSim);
        e->setText(0, T("（无）"));
        e->setFlags(Qt::NoItemFlags);
    }
    m_tree->expandAll();
    if (!keep.toString().empty()) {
        if (QTreeWidgetItem* it = findTreeItem(keep)) {
            m_tree->setCurrentItem(it);
        }
    }
}

QTreeWidgetItem* DeviceMgrDlg::findTreeItem(const ObjectId& id) const
{
    const QString sid = qs(id);
    QTreeWidgetItemIterator it(m_tree);
    while (*it) {
        if ((*it)->data(0, Qt::UserRole).toString() == sid) return *it;
        ++it;
    }
    return 0;
}

void DeviceMgrDlg::refreshStatusBar()
{
    int grabbing = 0, lost = 0, disc = 0;
    for (size_t i = 0; i < m_sol->inventory.size(); ++i) {
        const DeviceState st = HardwareRuntime::instance().state(m_sol->inventory[i].id).state;
        if (st == DeviceState::StateGrabbing) ++grabbing;
        else if (st == DeviceState::StateLost || st == DeviceState::StateFault) ++lost;
        else if (st == DeviceState::StateDisconnected) ++disc;
    }
    const std::vector<std::string> vendors = HardwareRuntime::instance().loadedCameraVendors();
    QString vendorText;
    for (size_t i = 0; i < vendors.size(); ++i) {
        if (i) vendorText += QString::fromUtf8("、");
        vendorText += qs(vendors[i]);
    }
    if (vendorText.isEmpty()) vendorText = T("无");
    m_statusBar->setText(
        T("设备 ") + QString::number(static_cast<int>(m_sol->inventory.size()))
        + T(" · 图源 ") + QString::number(static_cast<int>(m_sol->imageSources.size()))
        + T(" · 取流中 ") + QString::number(grabbing)
        + T(" · 已断开 ") + QString::number(lost)
        + T(" · 未连接 ") + QString::number(disc)
        + T("  相机插件：") + vendorText
        + T(" 已加载（") + QString::number(static_cast<int>(vendors.size())) + T(" 个）"));
}

ObjectId DeviceMgrDlg::currentId() const { return m_selId; }
DeviceMgrDlg::SelKind DeviceMgrDlg::currentSelKind() const { return m_selKind; }

void DeviceMgrDlg::onTreeSelectionChanged()
{
    // 先停掉当前预览，避免 showSelection 在 m_selId 已切换后停错设备
    if (m_previewTimer && m_previewTimer->isActive()) {
        m_previewTimer->stop();
        if (m_selKind == SelKind::SelDevice && !m_selId.toString().empty()) {
            HardwareRuntime::instance().stopGrabbing(m_selId, 0);
        }
    }
    QTreeWidgetItem* it = m_tree->currentItem();
    if (!it || it->data(0, Qt::UserRole + 1).toString() == QLatin1String("group")) {
        m_selKind = SelKind::SelNone;
        m_selId = ObjectId();
        showSelection();
        return;
    }
    m_selId = oid(it->data(0, Qt::UserRole).toString());
    m_selKind = (it->data(0, Qt::UserRole + 1).toString() == QLatin1String("image"))
        ? SelKind::SelImageSource : SelKind::SelDevice;
    showSelection();
}

void DeviceMgrDlg::clearPropertyEditors()
{
    m_sectionBodies.clear();
    m_sectionTitles.clear();
    if (!m_propLay) return;
    while (QLayoutItem* item = m_propLay->takeAt(0)) {
        if (QWidget* w = item->widget()) w->deleteLater();
        delete item;
    }
    m_edName = 0; m_ckAutoConnect = 0; m_ckReconnect = 0; m_spReconnectMs = 0;
    m_spExposure = 0; m_spGain = 0; m_cbTrigger = 0; m_edTriggerSource = 0; m_spTriggerDelay = 0;
    m_edPixelFormat = 0; m_spRoiX = m_spRoiY = m_spRoiW = m_spRoiH = 0; m_spFrameRate = 0;
    m_cbCommChannel = 0; m_spSlaveId = 0; m_edFolder = 0; m_ckLoop = 0;
    m_cbSort = 0; m_btnBrowseFolder = 0; m_dirList = 0;
    m_edVendorName = 0; m_cbVendorType = 0; m_edVendorValue = 0;
    m_propLay->addStretch(1);
}

void DeviceMgrDlg::buildCameraProperties(HardwareDevice* d)
{
    clearPropertyEditors();
    m_updatingUi = true;

    QWidget* basicBody = addCollapsibleSection(T("基本信息"), QString(), true);
    QFormLayout* bf = new QFormLayout(basicBody);
    m_edName = new QLineEdit(qs(d->name), basicBody);
    bf->addRow(T("名称"), m_edName);
    bf->addRow(T("厂商 / 型号"), new QLabel(qs(d->identity.vendor) + QLatin1String(" / ") + qs(d->identity.model), basicBody));
    bf->addRow(T("序列号"), new QLabel(qs(d->identity.serialNumber), basicBody));
    bf->addRow(T("接口"), new QLabel(qs(deviceTransportTitle(d->identity.transport)), basicBody));

    QWidget* connBody = addCollapsibleSection(T("连接"), QString(), true);
    QFormLayout* cf = new QFormLayout(connBody);
    m_ckAutoConnect = new QCheckBox(T("启动时自动连接"), connBody);
    m_ckAutoConnect->setChecked(d->autoConnect);
    m_ckReconnect = new QCheckBox(T("自动重连"), connBody);
    m_ckReconnect->setChecked(d->cameraSettings.reconnect.enabled);
    m_spReconnectMs = new QSpinBox(connBody);
    m_spReconnectMs->setRange(100, 600000);
    m_spReconnectMs->setValue(d->cameraSettings.reconnect.intervalMs);
    cf->addRow(m_ckAutoConnect);
    cf->addRow(m_ckReconnect);
    cf->addRow(T("重连间隔(ms)"), m_spReconnectMs);

    QWidget* expBody = addCollapsibleSection(T("曝光与增益"), QString(), true);
    QFormLayout* ef = new QFormLayout(expBody);
    m_spExposure = new QDoubleSpinBox(expBody);
    m_spExposure->setRange(1.0, 1e9); m_spExposure->setDecimals(1); m_spExposure->setValue(d->cameraSettings.exposureUs);
    m_spGain = new QDoubleSpinBox(expBody);
    m_spGain->setRange(-1000.0, 1000.0); m_spGain->setDecimals(3); m_spGain->setValue(d->cameraSettings.gain);
    ef->addRow(T("曝光(us)"), m_spExposure);
    ef->addRow(T("增益"), m_spGain);

    QWidget* trigBody = addCollapsibleSection(T("触发"), QString(), true);
    QFormLayout* tf = new QFormLayout(trigBody);
    m_cbTrigger = new QComboBox(trigBody);
    m_cbTrigger->addItem(T("连续"), QString::fromLatin1("continuous"));
    m_cbTrigger->addItem(T("软触发"), QString::fromLatin1("software"));
    m_cbTrigger->addItem(T("硬触发"), QString::fromLatin1("hardware"));
    m_cbTrigger->setCurrentIndex(m_cbTrigger->findData(qs(cameraTriggerSettingToPersist(d->cameraSettings.triggerMode))));
    m_edTriggerSource = new QLineEdit(qs(d->cameraSettings.triggerSource), trigBody);
    m_spTriggerDelay = new QDoubleSpinBox(trigBody);
    m_spTriggerDelay->setRange(0.0, 1e9); m_spTriggerDelay->setValue(d->cameraSettings.triggerDelayUs);
    tf->addRow(T("触发模式"), m_cbTrigger);
    tf->addRow(T("触发源"), m_edTriggerSource);
    tf->addRow(T("触发延迟(us)"), m_spTriggerDelay);

    QWidget* imgBody = addCollapsibleSection(T("图像格式与 ROI"), QString(), true);
    QFormLayout* imf = new QFormLayout(imgBody);
    m_edPixelFormat = new QLineEdit(qs(d->cameraSettings.pixelFormat), imgBody);
    m_spRoiX = new QSpinBox(imgBody); m_spRoiX->setRange(0, 100000); m_spRoiX->setValue(d->cameraSettings.roi.x);
    m_spRoiY = new QSpinBox(imgBody); m_spRoiY->setRange(0, 100000); m_spRoiY->setValue(d->cameraSettings.roi.y);
    m_spRoiW = new QSpinBox(imgBody); m_spRoiW->setRange(0, 100000); m_spRoiW->setValue(d->cameraSettings.roi.w);
    m_spRoiH = new QSpinBox(imgBody); m_spRoiH->setRange(0, 100000); m_spRoiH->setValue(d->cameraSettings.roi.h);
    m_spFrameRate = new QDoubleSpinBox(imgBody); m_spFrameRate->setRange(0.0, 1000.0); m_spFrameRate->setDecimals(2); m_spFrameRate->setValue(d->cameraSettings.frameRate);
    imf->addRow(T("像素格式"), m_edPixelFormat);
    imf->addRow(T("ROI X"), m_spRoiX);
    imf->addRow(T("ROI Y"), m_spRoiY);
    imf->addRow(T("ROI W"), m_spRoiW);
    imf->addRow(T("ROI H"), m_spRoiH);
    imf->addRow(T("帧率"), m_spFrameRate);

    QWidget* vendorBody = addCollapsibleSection(T("厂商参数"), T("按名称读写 GenICam 特征"), false);
    QFormLayout* vf = new QFormLayout(vendorBody);
    m_edVendorName = new QLineEdit(vendorBody);
    m_edVendorName->setPlaceholderText(T("特征名"));
    m_cbVendorType = new QComboBox(vendorBody);
    m_cbVendorType->addItem(QString::fromLatin1("Float"), QString::fromLatin1("float"));
    m_cbVendorType->addItem(QString::fromLatin1("Int"), QString::fromLatin1("int"));
    m_cbVendorType->addItem(QString::fromLatin1("Bool"), QString::fromLatin1("bool"));
    m_cbVendorType->addItem(QString::fromLatin1("Enum"), QString::fromLatin1("enum"));
    m_cbVendorType->addItem(QString::fromLatin1("String"), QString::fromLatin1("string"));
    m_edVendorValue = new QLineEdit(vendorBody);
    QPushButton* getFeat = new QPushButton(T("读取"), vendorBody);
    QPushButton* setFeat = new QPushButton(T("写入"), vendorBody);
    connect(getFeat, SIGNAL(clicked()), this, SLOT(onVendorFeatureGet()));
    connect(setFeat, SIGNAL(clicked()), this, SLOT(onVendorFeatureSet()));
    vf->addRow(T("名称"), m_edVendorName);
    vf->addRow(T("类型"), m_cbVendorType);
    vf->addRow(T("值"), m_edVendorValue);
    QHBoxLayout* featBtn = new QHBoxLayout();
    featBtn->addWidget(getFeat);
    featBtn->addWidget(setFeat);
    vf->addRow(featBtn);

    const std::vector<ReferenceInfo> refs = m_store->referencesOf(d->id);
    QWidget* refBody = addCollapsibleSection(T("引用"), QString::number(static_cast<int>(refs.size())) + T(" 处"), false);
    QFormLayout* rf = new QFormLayout(refBody);
    QLabel* refTable = new QLabel(refBody);
    refTable->setWordWrap(true);
    QString refText = T("类型") + QLatin1String(" | ") + T("位置") + QLatin1String(" | ") + T("用途") + QString::fromLatin1("\n");
    for (size_t i = 0; i < refs.size(); ++i) {
        refText += qs(refs[i].type) + QLatin1String(" | ") + qs(refs[i].location)
                   + QLatin1String(" | ") + qs(refs[i].usage) + QString::fromLatin1("\n");
    }
    if (refs.empty()) {
        refText += T("没有引用。");
    } else {
        refText += T("删除此设备前，需要先解除以上引用，或选择替换为其他设备。");
    }
    refTable->setText(refText);
    rf->addRow(refTable);

    const DeviceRuntimeState st = HardwareRuntime::instance().state(d->id);
    QString statsRt = T("帧数 ") + QString::number(static_cast<qulonglong>(st.frameCount))
        + QLatin1String(" · ") + T("丢帧 ") + QString::number(static_cast<qulonglong>(st.dropCount))
        + QLatin1String(" · ") + T("重连 ") + QString::number(st.reconnectCount);
    QWidget* logBody = addCollapsibleSection(T("统计与日志"), statsRt, false);
    QFormLayout* lf = new QFormLayout(logBody);
    QString logText = statsRt + QString::fromLatin1("\n");
    if (!st.lastErrorText.empty()) {
        logText += qs(st.lastErrorText);
    } else {
        logText += T("暂无事件");
    }
    lf->addRow(new QLabel(logText, logBody));

    applyPropFilter();
    m_updatingUi = false;
}

void DeviceMgrDlg::buildPlcProperties(HardwareDevice* d)
{
    clearPropertyEditors();
    m_updatingUi = true;
    QWidget* basicBody = addCollapsibleSection(T("基本信息"), QString(), true);
    QFormLayout* bf = new QFormLayout(basicBody);
    m_edName = new QLineEdit(qs(d->name), basicBody);
    bf->addRow(T("名称"), m_edName);
    bf->addRow(T("种类"), new QLabel(T("PLC"), basicBody));

    QWidget* connBody = addCollapsibleSection(T("连接"), QString(), true);
    QFormLayout* cf = new QFormLayout(connBody);
    m_cbCommChannel = new QComboBox(connBody);
    m_cbCommChannel->addItem(T("(未选择)"), QString());
    for (size_t i = 0; i < m_sol->commChannels.size(); ++i) {
        m_cbCommChannel->addItem(qs(m_sol->commChannels[i].name), qs(m_sol->commChannels[i].id));
    }
    const int ix = m_cbCommChannel->findData(qs(d->plcSettings.commChannelId));
    m_cbCommChannel->setCurrentIndex(ix >= 0 ? ix : 0);
    m_spSlaveId = new QSpinBox(connBody); m_spSlaveId->setRange(0, 247); m_spSlaveId->setValue(d->plcSettings.slaveId);
    m_ckAutoConnect = new QCheckBox(T("启动时自动连接"), connBody); m_ckAutoConnect->setChecked(d->autoConnect);
    cf->addRow(T("通信通道"), m_cbCommChannel);
    cf->addRow(T("从站号"), m_spSlaveId);
    cf->addRow(m_ckAutoConnect);

    const std::vector<ReferenceInfo> refs = m_store->referencesOf(d->id);
    QWidget* refBody = addCollapsibleSection(T("引用"), QString::number(static_cast<int>(refs.size())) + T(" 处"), false);
    QFormLayout* rf = new QFormLayout(refBody);
    QString refText;
    for (size_t i = 0; i < refs.size(); ++i) {
        refText += qs(refs[i].type) + QLatin1String(" | ") + qs(refs[i].location)
                   + QLatin1String(" | ") + qs(refs[i].usage) + QString::fromLatin1("\n");
    }
    if (refText.isEmpty()) refText = T("没有引用。");
    rf->addRow(new QLabel(refText, refBody));

    applyPropFilter();
    m_updatingUi = false;
}

void DeviceMgrDlg::buildLightProperties(HardwareDevice* d)
{
    clearPropertyEditors();
    QWidget* basicBody = addCollapsibleSection(T("基本信息"), QString(), true);
    QFormLayout* bf = new QFormLayout(basicBody);
    m_edName = new QLineEdit(qs(d->name), basicBody);
    bf->addRow(T("名称"), m_edName);
    bf->addRow(T("说明"), new QLabel(T("暂无可用驱动"), basicBody));
    applyPropFilter();
}

void DeviceMgrDlg::buildIoProperties(HardwareDevice* d) { buildLightProperties(d); }

void DeviceMgrDlg::buildImageSourceProperties(ImageSourceConfig* s)
{
    clearPropertyEditors();
    m_updatingUi = true;
    QWidget* basicBody = addCollapsibleSection(T("基本信息"), QString(), true);
    QFormLayout* bf = new QFormLayout(basicBody);
    m_edName = new QLineEdit(qs(s->name), basicBody);
    bf->addRow(T("名称"), m_edName);
    bf->addRow(T("图源类型"), new QLabel(qs(imageSourceKindTitle(s->sourceKind)), basicBody));

    QWidget* setBody = addCollapsibleSection(T("图源设置"), QString(), true);
    QFormLayout* sf = new QFormLayout(setBody);
    QWidget* folderRow = new QWidget(setBody);
    QHBoxLayout* folderLay = new QHBoxLayout(folderRow);
    folderLay->setContentsMargins(0, 0, 0, 0);
    m_edFolder = new QLineEdit(qs(s->folder), folderRow);
    m_btnBrowseFolder = new QPushButton(T("浏览…"), folderRow);
    connect(m_btnBrowseFolder, SIGNAL(clicked()), this, SLOT(onBrowseFolder()));
    folderLay->addWidget(m_edFolder, 1);
    folderLay->addWidget(m_btnBrowseFolder);
    m_ckLoop = new QCheckBox(T("循环播放"), setBody); m_ckLoop->setChecked(s->loop);
    m_cbSort = new QComboBox(setBody);
    m_cbSort->addItem(T("按文件名"), QString::fromLatin1("name"));
    m_cbSort->addItem(T("按修改时间"), QString::fromLatin1("mtime"));
    m_cbSort->addItem(T("按文件大小"), QString::fromLatin1("size"));
    int sortIx = m_cbSort->findData(qs(s->sortMode));
    if (sortIx < 0) sortIx = 0;
    m_cbSort->setCurrentIndex(sortIx);
    sf->addRow(T("目录"), folderRow);
    sf->addRow(m_ckLoop);
    sf->addRow(T("排序"), m_cbSort);
    if (s->sourceKind == ImageSourceKind::SourceFileList) {
        sf->addRow(T("文件数"), new QLabel(QString::number(static_cast<int>(s->files.size())), setBody));
    }

    int fileCount = static_cast<int>(s->files.size());
    if (s->sourceKind == ImageSourceKind::SourceFolder && !s->folder.empty()) {
        QDir dir(qs(s->folder));
        const QStringList names = dir.entryList(QStringList() << QString::fromLatin1("*.png") << QString::fromLatin1("*.bmp")
            << QString::fromLatin1("*.jpg") << QString::fromLatin1("*.jpeg") << QString::fromLatin1("*.tif") << QString::fromLatin1("*.tiff"),
            QDir::Files, QDir::Name);
        fileCount = names.size();
    }
    QWidget* dirBody = addCollapsibleSection(T("目录内容"), QString::number(fileCount) + T(" 张"), true);
    QVBoxLayout* dl = new QVBoxLayout(dirBody);
    m_dirList = new QListWidget(dirBody);
    dl->addWidget(m_dirList);
    refreshDirectoryList(s);

    const std::vector<ReferenceInfo> refs = m_store->referencesOf(s->id);
    QWidget* refBody = addCollapsibleSection(T("引用"), QString::number(static_cast<int>(refs.size())) + T(" 处"), false);
    QFormLayout* rf = new QFormLayout(refBody);
    QString refText;
    for (size_t i = 0; i < refs.size(); ++i) {
        refText += qs(refs[i].type) + QLatin1String(" | ") + qs(refs[i].location)
                   + QLatin1String(" | ") + qs(refs[i].usage) + QString::fromLatin1("\n");
    }
    if (refText.isEmpty()) refText = T("没有引用。");
    rf->addRow(new QLabel(refText, refBody));

    applyPropFilter();
    m_updatingUi = false;
}

void DeviceMgrDlg::showSelection()
{
    // 预览停止已在 onTreeSelectionChanged 对旧选择处理
    if (m_selKind == SelKind::SelNone) {
        m_workTitle->setText(T("未选择"));
        m_workSub->clear();
        clearPropertyEditors();
        updateActionButtons();
        return;
    }
    if (m_selKind == SelKind::SelImageSource) {
        ImageSourceConfig* s = m_sol->findImageSource(m_selId);
        if (!s) return;
        m_workTitle->setText(qs(s->name));
        m_workSub->setText(T("仿真图源 · ") + qs(imageSourceKindTitle(s->sourceKind)));
        m_workStack->setCurrentWidget(m_preview);
        buildImageSourceProperties(s);
        std::string err;
        ParamMap runtime;
        HsCommData::HsImage img;
        if (s->sourceKind == ImageSourceKind::SourceFileList) {
            std::string packed;
            for (size_t i = 0; i < s->files.size(); ++i) {
                if (i) packed += "\n";
                packed += s->files[i];
            }
            runtime.insert("images", packed);
            img = VirtualCamFileSource::grab(std::string(), "images", &runtime, 1, &err);
        } else {
            img = VirtualCamFileSource::grab(s->folder, "folder", &runtime, 1, &err);
        }
        if (!img.isNull()) {
            showHsImage(m_preview, img);
        }
        updateActionButtons();
        return;
    }
    HardwareDevice* d = m_sol->findDevice(m_selId);
    if (!d) return;
    const DeviceRuntimeState st = HardwareRuntime::instance().state(d->id);
    m_workTitle->setText(qs(d->name));
    m_workSub->setText(qs(deviceKindTitle(d->kind)) + QLatin1String(" · ") + qs(deviceStateTitle(st.state)));
    if (d->kind == DeviceKind::DeviceCamera) {
        m_workStack->setCurrentWidget(m_preview);
        buildCameraProperties(d);
    } else {
        m_workStack->setCurrentWidget(m_statusPane);
        QString body = T("当前状态：") + qs(deviceStateTitle(st.state)) + QLatin1Char('\n');
        if (d->kind == DeviceKind::DevicePlc) {
            body += T("通信通道：") + qs(d->plcSettings.commChannelId) + QLatin1Char('\n');
            body += T("从站号：") + QString::number(d->plcSettings.slaveId) + QLatin1Char('\n');
        } else {
            body += T("暂无可用驱动。");
        }
        if (!st.lastErrorText.empty()) {
            body += T("最近错误：") + qs(st.lastErrorText);
        }
        m_statusBody->setText(body);
        if (d->kind == DeviceKind::DevicePlc) buildPlcProperties(d);
        else if (d->kind == DeviceKind::DeviceLight) buildLightProperties(d);
        else buildIoProperties(d);
    }
    updateActionButtons();
}

void DeviceMgrDlg::updateActionButtons()
{
    const bool isCam = (m_selKind == SelKind::SelDevice && m_sol->findDevice(m_selId)
                        && m_sol->findDevice(m_selId)->kind == DeviceKind::DeviceCamera);
    const bool isPlc = (m_selKind == SelKind::SelDevice && m_sol->findDevice(m_selId)
                        && m_sol->findDevice(m_selId)->kind == DeviceKind::DevicePlc);
    const bool isImg = (m_selKind == SelKind::SelImageSource);
    DeviceState st = DeviceState::StateDisconnected;
    if (m_selKind == SelKind::SelDevice) {
        st = HardwareRuntime::instance().state(m_selId).state;
    }
    const bool connected = (st == DeviceState::StateConnected
        || st == DeviceState::StateGrabbing
        || st == DeviceState::StateConnecting);
    m_btnConnect->setEnabled((isCam || isPlc) && !connected);
    m_btnDisconnect->setEnabled((isCam || isPlc) && st != DeviceState::StateDisconnected);
    if (isImg) {
        m_btnConnect->setText(T("上一张"));
        m_btnDisconnect->setText(T("下一张"));
        m_btnGrabOne->setText(T("采一帧"));
        m_btnPreview->setText(T("连续播放"));
        m_btnStop->setText(T("停止"));
        m_btnConnect->setEnabled(true);
        m_btnDisconnect->setEnabled(true);
        m_btnGrabOne->setEnabled(true);
        m_btnPreview->setEnabled(!m_previewTimer->isActive());
        m_btnStop->setEnabled(m_previewTimer->isActive());
        m_btnSoftTrigger->setEnabled(false);
        m_btnSoftTrigger->setVisible(false);
    } else {
        m_btnConnect->setText(T("连接"));
        m_btnDisconnect->setText(T("断开"));
        m_btnGrabOne->setText(T("采一帧"));
        m_btnPreview->setText(T("连续预览"));
        m_btnStop->setText(T("停止"));
        m_btnSoftTrigger->setVisible(true);
        m_btnGrabOne->setEnabled(isCam && connected);
        m_btnPreview->setEnabled(isCam && connected && st != DeviceState::StateGrabbing);
        m_btnStop->setEnabled(isCam && st == DeviceState::StateGrabbing);
        bool soft = false;
        if (isCam) {
            HardwareDevice* d = m_sol->findDevice(m_selId);
            soft = d && d->cameraSettings.triggerMode == CameraTriggerSetting::TriggerSoftware && connected;
        }
        m_btnSoftTrigger->setEnabled(soft);
    }
    updateBottomButtons();
    if (m_plcTestHost) {
        m_plcTestHost->setVisible(isPlc);
        if (m_btnPlcRead) {
            m_btnPlcRead->setEnabled(isPlc && connected);
        }
    }
}

void DeviceMgrDlg::applyCameraEditorsToDevice(HardwareDevice* d)
{
    if (!d) return;
    if (m_edName) d->name = ss(m_edName->text().trimmed());
    if (m_ckAutoConnect) d->autoConnect = m_ckAutoConnect->isChecked();
    if (m_ckReconnect) d->cameraSettings.reconnect.enabled = m_ckReconnect->isChecked();
    if (m_spReconnectMs) d->cameraSettings.reconnect.intervalMs = m_spReconnectMs->value();
    if (m_spExposure) d->cameraSettings.exposureUs = m_spExposure->value();
    if (m_spGain) d->cameraSettings.gain = m_spGain->value();
    if (m_cbTrigger) {
        d->cameraSettings.triggerMode = cameraTriggerSettingFromPersist(ss(m_cbTrigger->currentData().toString()));
    }
    if (m_edTriggerSource) d->cameraSettings.triggerSource = ss(m_edTriggerSource->text().trimmed());
    if (m_spTriggerDelay) d->cameraSettings.triggerDelayUs = m_spTriggerDelay->value();
    if (m_edPixelFormat) d->cameraSettings.pixelFormat = ss(m_edPixelFormat->text().trimmed());
    if (m_spRoiX) d->cameraSettings.roi.x = m_spRoiX->value();
    if (m_spRoiY) d->cameraSettings.roi.y = m_spRoiY->value();
    if (m_spRoiW) d->cameraSettings.roi.w = m_spRoiW->value();
    if (m_spRoiH) d->cameraSettings.roi.h = m_spRoiH->value();
    if (m_spFrameRate) d->cameraSettings.frameRate = m_spFrameRate->value();
    if (m_cbCommChannel) d->plcSettings.commChannelId = ss(m_cbCommChannel->currentData().toString());
    if (m_spSlaveId) d->plcSettings.slaveId = m_spSlaveId->value();
    d->syncParamsFromSettings();
}

void DeviceMgrDlg::onAddDevice()
{
    AddDeviceDlg dlg(m_session, m_sol, m_store, this);
    if (dlg.exec() == QDialog::Accepted) {
        rebuildTree();
        refreshStatusBar();
        const ObjectId id = dlg.addedId();
        if (!id.toString().empty()) {
            if (QTreeWidgetItem* it = findTreeItem(id)) {
                m_tree->setCurrentItem(it);
            }
        }
    }
}

void DeviceMgrDlg::onRefreshDiscover()
{
    HardwareRuntime::instance().discover(DeviceKind::DeviceCamera);
    refreshStatusBar();
    QMessageBox::information(this, T("刷新发现"), T("已重新枚举相机插件。"));
}

void DeviceMgrDlg::onConnectAll()
{
    for (size_t i = 0; i < m_sol->inventory.size(); ++i) {
        const HardwareDevice& d = m_sol->inventory[i];
        if (d.kind == DeviceKind::DeviceCamera || d.kind == DeviceKind::DevicePlc) {
            std::string err;
            HardwareRuntime::instance().connect(d.id, &err);
        }
    }
    rebuildTree();
    updateActionButtons();
}

void DeviceMgrDlg::onDisconnectAll()
{
    for (size_t i = 0; i < m_sol->inventory.size(); ++i) {
        HardwareRuntime::instance().disconnect(m_sol->inventory[i].id);
    }
    if (m_previewTimer->isActive()) m_previewTimer->stop();
    rebuildTree();
    updateActionButtons();
}

void DeviceMgrDlg::onOpenCommMgr()
{
    CommMgrDlg dlg(m_session, m_sol, this);
    dlg.exec();
}

void DeviceMgrDlg::onConnect()
{
    if (m_selKind == SelKind::SelImageSource) {
        onImagePrev();
        return;
    }
    std::string err;
    if (!HardwareRuntime::instance().connect(m_selId, &err)) {
        QMessageBox::warning(this, T("连接"), qs(err));
    }
    showSelection();
}

void DeviceMgrDlg::onDisconnect()
{
    if (m_selKind == SelKind::SelImageSource) {
        onImageNext();
        return;
    }
    if (m_previewTimer->isActive()) m_previewTimer->stop();
    HardwareRuntime::instance().disconnect(m_selId);
    showSelection();
}

void DeviceMgrDlg::onImagePrev()
{
    if (m_nImageFrame > 0) {
        --m_nImageFrame;
    }
    showImageSourceFrame();
}

void DeviceMgrDlg::onImageNext()
{
    ++m_nImageFrame;
    showImageSourceFrame();
}

void DeviceMgrDlg::showImageSourceFrame()
{
    ImageSourceConfig* s = m_sol->findImageSource(m_selId);
    if (!s) {
        return;
    }
    std::string err;
    ParamMap runtime;
    HsCommData::HsImage img;
    const int64_t fid = static_cast<int64_t>(m_nImageFrame) + 1;
    if (s->sourceKind == ImageSourceKind::SourceFileList) {
        std::string packed;
        for (size_t i = 0; i < s->files.size(); ++i) {
            if (i) {
                packed += "\n";
            }
            packed += s->files[i];
        }
        runtime.insert("images", packed);
        runtime.insert("index", static_cast<double>(m_nImageFrame));
        img = VirtualCamFileSource::grab(std::string(), "images", &runtime, fid, &err);
        if (!s->files.empty()) {
            m_nImageFrame = m_nImageFrame % static_cast<int>(s->files.size());
        }
    } else {
        runtime.insert("index", static_cast<double>(m_nImageFrame));
        img = VirtualCamFileSource::grab(s->folder, "folder", &runtime, fid, &err);
    }
    if (!img.isNull()) {
        showHsImage(m_preview, img);
        QString fileName;
        if (s->sourceKind == ImageSourceKind::SourceFileList && !s->files.empty()) {
            const int idx = m_nImageFrame % static_cast<int>(s->files.size());
            fileName = qs(s->files[static_cast<size_t>(idx)]);
        }
        updatePreviewHud(img.width, img.height, img.frameId, QString(), true, fileName);
    }
    updateActionButtons();
}

void DeviceMgrDlg::onImportDevices()
{
    const QString path = QFileDialog::getOpenFileName(this, T("导入"), QString(), T("硬件清单 (*.json);;所有文件 (*.*)"));
    if (path.isEmpty()) {
        return;
    }
    std::string err;
    if (!VisionCfgMgr::importHardware(m_sol, ss(path), &err)) {
        QMessageBox::warning(this, T("导入"), qs(err));
        return;
    }
    rebuildTree();
    refreshStatusBar();
    showSelection();
}

void DeviceMgrDlg::onExportDevices()
{
    const QString path = QFileDialog::getSaveFileName(this, T("导出"), QString::fromLatin1("hardware.json"), T("硬件清单 (*.json);;所有文件 (*.*)"));
    if (path.isEmpty()) {
        return;
    }
    std::string err;
    if (!VisionCfgMgr::exportHardware(*m_sol, ss(path), &err)) {
        QMessageBox::warning(this, T("导出"), qs(err));
        return;
    }
    QMessageBox::information(this, T("导出"), T("已导出。"));
}

void DeviceMgrDlg::onGrabOne()
{
    if (m_selKind == SelKind::SelImageSource) {
        showSelection();
        return;
    }
    std::string err;
    const HsCommData::HsImage img = HardwareRuntime::instance().grabOne(m_selId, 3000, &err);
    if (img.isNull()) {
        QMessageBox::warning(this, T("采一帧"), qs(err));
        return;
    }
    showHsImage(m_preview, img);
    updateActionButtons();
}

void DeviceMgrDlg::onStartPreview()
{
    if (m_selKind == SelKind::SelImageSource) {
        m_previewTimer->start();
        updateActionButtons();
        return;
    }
    std::string err;
    if (!HardwareRuntime::instance().startGrabbing(m_selId, &err)) {
        QMessageBox::warning(this, T("连续预览"), qs(err));
        return;
    }
    m_previewTimer->start();
    updateActionButtons();
    rebuildTree();
}

void DeviceMgrDlg::onStopPreview()
{
    m_previewTimer->stop();
    if (m_selKind == SelKind::SelDevice) {
        HardwareRuntime::instance().stopGrabbing(m_selId, 0);
        rebuildTree();
    }
    updateActionButtons();
}

void DeviceMgrDlg::onSoftTrigger()
{
    std::string err;
    if (!HardwareRuntime::instance().softwareTrigger(m_selId, &err)) {
        QMessageBox::warning(this, T("软触发"), qs(err));
    }
}

void DeviceMgrDlg::onPreviewTick()
{
    if (m_selKind == SelKind::SelImageSource) {
        ++m_nImageFrame;
        showImageSourceFrame();
        return;
    }
    std::string err;
    const HsCommData::HsImage img = HardwareRuntime::instance().grabOne(m_selId, 100, &err);
    if (!img.isNull()) {
        showHsImage(m_preview, img);
        QString enc = m_hudPixelFormat;
        if (enc.isEmpty()) {
            enc = QString::fromLatin1("Mono8");
        }
        updatePreviewHud(img.width, img.height, img.frameId, enc, false, QString());
    }
}

void DeviceMgrDlg::onApplyToCamera()
{
    HardwareDevice* d = m_sol->findDevice(m_selId);
    if (!d) return;
    applyCameraEditorsToDevice(d);
    std::string err;
    if (!HardwareRuntime::instance().applySettings(m_selId, &err)) {
        QMessageBox::warning(this, T("应用到相机"), qs(err));
    }
}

void DeviceMgrDlg::onReadBackCamera()
{
    CameraSettings s;
    std::string err;
    if (!HardwareRuntime::instance().readBackSettings(m_selId, &s, &err)) {
        QMessageBox::warning(this, T("从相机回读"), qs(err));
        return;
    }
    HardwareDevice* d = m_sol->findDevice(m_selId);
    if (!d) return;
    d->cameraSettings = s;
    buildCameraProperties(d);
}

void DeviceMgrDlg::onSaveDeviceDefaults()
{
    HardwareDevice* d = m_sol->findDevice(m_selId);
    if (!d) return;
    applyCameraEditorsToDevice(d);
    std::string err;
    if (!m_store->updateDevice(*d, &err)) {
        QMessageBox::warning(this, T("保存"), qs(err));
        return;
    }
    rebuildTree();
}

void DeviceMgrDlg::onSaveImageSource()
{
    ImageSourceConfig* s = m_sol->findImageSource(m_selId);
    if (!s) return;
    applyImageSourceEditors(s);
    std::string err;
    if (!m_store->updateImageSource(*s, &err)) {
        QMessageBox::warning(this, T("保存"), qs(err));
        return;
    }
    refreshDirectoryList(s);
    rebuildTree();
}

void DeviceMgrDlg::onFilterChanged(const QString&)
{
    rebuildTree();
}

void DeviceMgrDlg::onTreeContextMenu(const QPoint& pos)
{
    QTreeWidgetItem* it = m_tree->itemAt(pos);
    if (!it || it->data(0, Qt::UserRole + 1).toString() == QLatin1String("group")) return;
    m_tree->setCurrentItem(it);
    QMenu menu(this);
    menu.addAction(T("连接"), this, SLOT(onConnect()));
    menu.addAction(T("断开"), this, SLOT(onDisconnect()));
    menu.addSeparator();
    menu.addAction(T("复制"), this, SLOT(onCopyDevice()));
    menu.addAction(T("重命名"), this, SLOT(onRename()));
    menu.addAction(T("查看引用"), this, SLOT(onShowReferences()));
    menu.addAction(T("删除"), this, SLOT(onDelete()));
    menu.exec(m_tree->viewport()->mapToGlobal(pos));
}

void DeviceMgrDlg::onCopyDevice()
{
    if (m_selKind == SelKind::SelNone) {
        return;
    }
    std::string err;
    if (m_selKind == SelKind::SelDevice) {
        HardwareDevice* src = m_sol->findDevice(m_selId);
        if (!src) {
            return;
        }
        HardwareDevice d = *src;
        d.id = ObjectId::create();
        d.name = m_store->makeUniqueName(d.name);
        if (d.kind == DeviceKind::DeviceCamera) {
            d.identity.serialNumber.clear();
        }
        if (!m_store->addDevice(d, &err)) {
            QMessageBox::warning(this, T("复制"), qs(err));
            return;
        }
        m_selId = d.id;
    } else {
        ImageSourceConfig* src = m_sol->findImageSource(m_selId);
        if (!src) {
            return;
        }
        ImageSourceConfig s = *src;
        s.id = ObjectId::create();
        s.name = m_store->makeUniqueName(s.name);
        if (!m_store->addImageSource(s, &err)) {
            QMessageBox::warning(this, T("复制"), qs(err));
            return;
        }
        m_selId = s.id;
    }
    rebuildTree();
    refreshStatusBar();
    showSelection();
}

void DeviceMgrDlg::onRename()
{
    QString cur;
    if (m_selKind == SelKind::SelDevice) {
        HardwareDevice* d = m_sol->findDevice(m_selId);
        if (!d) return;
        cur = qs(d->name);
    } else if (m_selKind == SelKind::SelImageSource) {
        ImageSourceConfig* s = m_sol->findImageSource(m_selId);
        if (!s) return;
        cur = qs(s->name);
    } else return;
    bool ok = false;
    const QString name = QInputDialog::getText(this, T("重命名"), T("名称"), QLineEdit::Normal, cur, &ok);
    if (!ok || name.trimmed().isEmpty()) return;
    std::string err;
    if (m_selKind == SelKind::SelDevice) {
        HardwareDevice* d = m_sol->findDevice(m_selId);
        d->name = ss(name.trimmed());
        if (!m_store->updateDevice(*d, &err)) {
            QMessageBox::warning(this, T("重命名"), qs(err));
            return;
        }
    } else {
        ImageSourceConfig* s = m_sol->findImageSource(m_selId);
        s->name = ss(name.trimmed());
        if (!m_store->updateImageSource(*s, &err)) {
            QMessageBox::warning(this, T("重命名"), qs(err));
            return;
        }
    }
    rebuildTree();
    showSelection();
}

void DeviceMgrDlg::onDelete()
{
    const std::vector<ReferenceInfo> refs = m_store->referencesOf(m_selId);
    if (!refs.empty()) {
        QString msg = T("仍有引用，无法删除：\n");
        for (size_t i = 0; i < refs.size() && i < 8; ++i) {
            msg += qs(refs[i].type) + QLatin1String(" / ") + qs(refs[i].location) + QLatin1Char('\n');
        }
        QMessageBox::warning(this, T("删除"), msg);
        return;
    }
    if (QMessageBox::question(this, T("删除"), T("确认删除？")) != QMessageBox::Yes) return;
    std::string err;
    if (!m_store->remove(m_selId, RemovePolicy::RemoveRejectIfReferenced, &err)) {
        QMessageBox::warning(this, T("删除"), qs(err));
        return;
    }
    m_selKind = SelKind::SelNone;
    m_selId = ObjectId();
    rebuildTree();
    showSelection();
    refreshStatusBar();
}

void DeviceMgrDlg::onShowReferences()
{
    const std::vector<ReferenceInfo> refs = m_store->referencesOf(m_selId);
    if (refs.empty()) {
        QMessageBox::information(this, T("引用"), T("没有引用。"));
        return;
    }
    QString msg;
    for (size_t i = 0; i < refs.size(); ++i) {
        msg += qs(refs[i].type) + QLatin1String(" | ") + qs(refs[i].location)
               + QLatin1String(" | ") + qs(refs[i].usage) + QLatin1Char('\n');
    }
    QMessageBox::information(this, T("引用"), msg);
}

QWidget* DeviceMgrDlg::addCollapsibleSection(const QString& title, const QString& rightText, bool expanded)
{
    QWidget* wrap = new QWidget(m_propHost);
    QVBoxLayout* lay = new QVBoxLayout(wrap);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(2);
    QToolButton* hdr = new QToolButton(wrap);
    hdr->setCheckable(true);
    hdr->setChecked(expanded);
    hdr->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    hdr->setArrowType(expanded ? Qt::DownArrow : Qt::RightArrow);
    hdr->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    QString hdrText = title;
    if (!rightText.isEmpty()) {
        hdrText += QLatin1String("    ");
        hdrText += rightText;
    }
    hdr->setText(hdrText);
    QWidget* body = new QWidget(wrap);
    body->setVisible(expanded);
    lay->addWidget(hdr);
    lay->addWidget(body);
    m_sectionBodies.insert(hdr, body);
    m_sectionTitles.insert(hdr, title + QLatin1Char(' ') + rightText);
    connect(hdr, SIGNAL(toggled(bool)), this, SLOT(onPropSectionToggled(bool)));
    m_propLay->insertWidget(m_propLay->count() - 1, wrap);
    return body;
}

void DeviceMgrDlg::onPropSectionToggled(bool on)
{
    QToolButton* hdr = qobject_cast<QToolButton*>(sender());
    if (!hdr) {
        return;
    }
    QWidget* body = m_sectionBodies.value(hdr, 0);
    if (body) {
        body->setVisible(on);
    }
    hdr->setArrowType(on ? Qt::DownArrow : Qt::RightArrow);
}

void DeviceMgrDlg::onPropFilterChanged(const QString&)
{
    applyPropFilter();
}

void DeviceMgrDlg::applyPropFilter()
{
    if (!m_propFilter) {
        return;
    }
    const QString key = m_propFilter->text().trimmed();
    QHashIterator<QObject*, QWidget*> it(m_sectionBodies);
    while (it.hasNext()) {
        it.next();
        QToolButton* hdr = qobject_cast<QToolButton*>(it.key());
        QWidget* wrap = hdr ? hdr->parentWidget() : 0;
        if (!wrap) {
            continue;
        }
        if (key.isEmpty()) {
            wrap->setVisible(true);
            continue;
        }
        const QString title = m_sectionTitles.value(it.key());
        wrap->setVisible(title.contains(key, Qt::CaseInsensitive));
    }
}

void DeviceMgrDlg::updateBottomButtons()
{
    const bool isCam = (m_selKind == SelKind::SelDevice && m_sol->findDevice(m_selId)
                        && m_sol->findDevice(m_selId)->kind == DeviceKind::DeviceCamera);
    const bool isPlc = (m_selKind == SelKind::SelDevice && m_sol->findDevice(m_selId)
                        && m_sol->findDevice(m_selId)->kind == DeviceKind::DevicePlc);
    const bool isImg = (m_selKind == SelKind::SelImageSource);
    if (m_camBtnRow) {
        m_camBtnRow->setVisible(isCam);
    }
    if (m_genericBtnRow) {
        m_genericBtnRow->setVisible(isPlc || isImg || (m_selKind == SelKind::SelDevice && !isCam));
    }
}

void DeviceMgrDlg::updatePreviewHud(int width, int height, qint64 frameId, const QString& pixelFormat,
                                    bool imageSource, const QString& fileName)
{
    if (!m_preview) {
        return;
    }
    m_preview->clearDrawInfo(HsCtrl::DrawInfoSpace::DrawInfoWindow);
    if (width <= 0 || height <= 0) {
        return;
    }
    QString left;
    if (imageSource) {
        left = T("第 ") + QString::number(m_nImageFrame + 1) + T(" 张");
        if (!fileName.isEmpty()) {
            left += QLatin1String(" · ") + fileName;
        }
    } else {
        left = QString::number(width) + QChar(0x00d7) + QString::number(height);
        if (!pixelFormat.isEmpty()) {
            left += QLatin1String(" · ") + pixelFormat;
            m_hudPixelFormat = pixelFormat;
        }
        if (frameId > 0) {
            left += QLatin1String(" · ") + T("帧号 ") + QString::number(static_cast<qulonglong>(frameId));
        }
        HardwareDevice* d = m_sol->findDevice(m_selId);
        if (d && d->cameraSettings.frameRate > 0.0) {
            left += QLatin1String(" · ") + QString::number(d->cameraSettings.frameRate, 'f', 1) + QString::fromLatin1(" fps");
        }
    }
    m_preview->drawInfo(HsCtrl::DrawInfoSpace::DrawInfoWindow, left, QPointF(10, 8), 12, QColor(214, 214, 214));
}

void DeviceMgrDlg::refreshDirectoryList(ImageSourceConfig* s)
{
    if (!m_dirList || !s) {
        return;
    }
    m_dirList->clear();
    if (s->sourceKind == ImageSourceKind::SourceFileList) {
        for (size_t i = 0; i < s->files.size(); ++i) {
            m_dirList->addItem(qs(s->files[i]));
        }
        return;
    }
    if (s->folder.empty()) {
        return;
    }
    QDir dir(qs(s->folder));
    QDir::SortFlags sort = QDir::Name;
    if (s->sortMode == "mtime") {
        sort = QDir::Time;
    } else if (s->sortMode == "size") {
        sort = QDir::Size;
    }
    const QStringList names = dir.entryList(QStringList() << QString::fromLatin1("*.png") << QString::fromLatin1("*.bmp")
        << QString::fromLatin1("*.jpg") << QString::fromLatin1("*.jpeg") << QString::fromLatin1("*.tif") << QString::fromLatin1("*.tiff"),
        QDir::Files, sort);
    for (int i = 0; i < names.size(); ++i) {
        m_dirList->addItem(names.at(i));
    }
}

void DeviceMgrDlg::applyImageSourceEditors(ImageSourceConfig* s)
{
    if (!s) {
        return;
    }
    if (m_edName) {
        s->name = ss(m_edName->text().trimmed());
    }
    if (m_edFolder) {
        s->folder = ss(m_edFolder->text().trimmed());
    }
    if (m_ckLoop) {
        s->loop = m_ckLoop->isChecked();
    }
    if (m_cbSort) {
        s->sortMode = ss(m_cbSort->currentData().toString());
    }
}

void DeviceMgrDlg::onBrowseFolder()
{
    const QString dir = QFileDialog::getExistingDirectory(this, T("选择目录"), m_edFolder ? m_edFolder->text() : QString());
    if (dir.isEmpty() || !m_edFolder) {
        return;
    }
    m_edFolder->setText(dir);
}

void DeviceMgrDlg::onSaveGeneric()
{
    if (m_selKind == SelKind::SelImageSource) {
        onSaveImageSource();
        return;
    }
    HardwareDevice* d = m_sol->findDevice(m_selId);
    if (!d) {
        return;
    }
    applyCameraEditorsToDevice(d);
    std::string err;
    if (!m_store->updateDevice(*d, &err)) {
        QMessageBox::warning(this, T("保存"), qs(err));
        return;
    }
    rebuildTree();
}

void DeviceMgrDlg::onRestoreGeneric()
{
    showSelection();
}

void DeviceMgrDlg::onFitWindow()
{
    if (m_preview) {
        m_preview->fitToWindow();
    }
}

void DeviceMgrDlg::onZoomComboChanged(int index)
{
    if (!m_preview || index < 0 || !m_cbZoom) {
        return;
    }
    const qreal target = m_cbZoom->itemData(index).toDouble();
    if (target <= 0.0) {
        return;
    }
    m_preview->zoomActualSize();
    const qreal cur = m_preview->zoomScale();
    if (cur <= 0.0) {
        return;
    }
    // approximate by repeated zoom in/out
    int guard = 0;
    while (m_preview->zoomScale() < target * 0.98 && guard < 40) {
        m_preview->zoomIn();
        ++guard;
    }
    guard = 0;
    while (m_preview->zoomScale() > target * 1.02 && guard < 40) {
        m_preview->zoomOut();
        ++guard;
    }
}

void DeviceMgrDlg::onPlcReadRegister()
{
    HardwareDevice* d = m_sol->findDevice(m_selId);
    if (!d || d->kind != DeviceKind::DevicePlc) {
        return;
    }
    if (d->plcSettings.commChannelId.empty()) {
        d->syncSettingsFromParams();
    }
    const ObjectId channelId(d->plcSettings.commChannelId);
    if (!CommMgr::instance().isOpen(channelId)) {
        std::string err;
        if (!HardwareRuntime::instance().connect(m_selId, &err)) {
            m_lblPlcResult->setText(qs(err));
            return;
        }
    }
    bool ok = false;
    const int addr = m_edPlcRegAddr->text().trimmed().toInt(&ok);
    if (!ok || addr < 0) {
        m_lblPlcResult->setText(T("地址无效"));
        return;
    }
    std::vector<uint16_t> regs;
    std::string err;
    QElapsedTimer timer;
    timer.start();
    const bool okRead = CommMgr::instance().modbusReadRegs(
        channelId, std::string(), d->plcSettings.slaveId, ModbusTable::ModbusHolding,
        addr, 1, &regs, &err);
    const qint64 elapsed = timer.elapsed();
    if (!okRead || regs.empty()) {
        m_lblPlcResult->setText((err.empty() ? T("读取失败") : qs(err))
                                + QLatin1String("  (") + QString::number(elapsed) + QString::fromLatin1(" ms)"));
        return;
    }
    m_lblPlcResult->setText(QString::number(regs[0])
                            + QLatin1String("  (") + QString::number(elapsed) + QString::fromLatin1(" ms)"));
}

void DeviceMgrDlg::onVendorFeatureGet()
{
    if (!m_edVendorName || !m_edVendorValue || !m_cbVendorType) {
        return;
    }
    std::string err;
    if (!HardwareRuntime::instance().connect(m_selId, &err)) {
        QMessageBox::warning(this, T("厂商参数"), qs(err));
        return;
    }
    const QString name = m_edVendorName->text().trimmed();
    if (name.isEmpty()) {
        return;
    }
    const QString ty = m_cbVendorType->currentData().toString();
    std::string localErr;
    if (ty == QLatin1String("float")) {
        double v = 0.0;
        if (!HardwareRuntime::instance().getFeatureFloat(m_selId, ss(name).c_str(), &v, &localErr)) {
            QMessageBox::warning(this, T("厂商参数"), qs(localErr));
            return;
        }
        m_edVendorValue->setText(QString::number(v, 'g', 12));
    } else if (ty == QLatin1String("int")) {
        int64_t v = 0;
        if (!HardwareRuntime::instance().getFeatureInt(m_selId, ss(name).c_str(), &v, &localErr)) {
            QMessageBox::warning(this, T("厂商参数"), qs(localErr));
            return;
        }
        m_edVendorValue->setText(QString::number(static_cast<qint64>(v)));
    } else if (ty == QLatin1String("bool")) {
        bool v = false;
        if (!HardwareRuntime::instance().getFeatureBool(m_selId, ss(name).c_str(), &v, &localErr)) {
            QMessageBox::warning(this, T("厂商参数"), qs(localErr));
            return;
        }
        m_edVendorValue->setText(v ? QString::fromLatin1("true") : QString::fromLatin1("false"));
    } else if (ty == QLatin1String("enum")) {
        std::string v;
        if (!HardwareRuntime::instance().getFeatureEnum(m_selId, ss(name).c_str(), &v, &localErr)) {
            QMessageBox::warning(this, T("厂商参数"), qs(localErr));
            return;
        }
        m_edVendorValue->setText(qs(v));
    } else {
        std::string v;
        if (!HardwareRuntime::instance().getFeatureString(m_selId, ss(name).c_str(), &v, &localErr)) {
            QMessageBox::warning(this, T("厂商参数"), qs(localErr));
            return;
        }
        m_edVendorValue->setText(qs(v));
    }
}

void DeviceMgrDlg::onVendorFeatureSet()
{
    if (!m_edVendorName || !m_edVendorValue || !m_cbVendorType) {
        return;
    }
    std::string err;
    if (!HardwareRuntime::instance().connect(m_selId, &err)) {
        QMessageBox::warning(this, T("厂商参数"), qs(err));
        return;
    }
    const QString name = m_edVendorName->text().trimmed();
    if (name.isEmpty()) {
        return;
    }
    const QString ty = m_cbVendorType->currentData().toString();
    const QString val = m_edVendorValue->text().trimmed();
    std::string localErr;
    bool ok = false;
    if (ty == QLatin1String("float")) {
        ok = HardwareRuntime::instance().setFeatureFloat(m_selId, ss(name).c_str(), val.toDouble(), &localErr);
    } else if (ty == QLatin1String("int")) {
        ok = HardwareRuntime::instance().setFeatureInt(m_selId, ss(name).c_str(), val.toLongLong(), &localErr);
    } else if (ty == QLatin1String("bool")) {
        const bool b = (val == QLatin1String("1") || val.compare(QLatin1String("true"), Qt::CaseInsensitive) == 0);
        ok = HardwareRuntime::instance().setFeatureBool(m_selId, ss(name).c_str(), b, &localErr);
    } else if (ty == QLatin1String("enum")) {
        ok = HardwareRuntime::instance().setFeatureEnum(m_selId, ss(name).c_str(), ss(val).c_str(), &localErr);
    } else {
        ok = HardwareRuntime::instance().setFeatureString(m_selId, ss(name).c_str(), ss(val).c_str(), &localErr);
    }
    if (!ok) {
        QMessageBox::warning(this, T("厂商参数"), qs(localErr));
    }
}

}

#include "moc_DeviceMgrDlg.cpp"
