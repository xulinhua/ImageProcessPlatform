/**
 * @file DeskView.cpp
 * @brief 远程会话窗口
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "DeskView.h"
#include "Messages.h"
#include "RemoteTheme.h"

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDateTime>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <QWheelEvent>

namespace Vision {

DeskPicture::DeskPicture(DeskView* owner, QWidget* parent)
    : QWidget(parent)
    , m_owner(owner)
    , m_fit(true)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(320, 180);
}

void DeskPicture::setFrame(const QImage& image)
{
    m_image = image;
    update();
}

void DeskPicture::setFit(bool fit)
{
    m_fit = fit;
    update();
}

bool DeskPicture::mapToRemote(const QPoint& local, int imageW, int imageH, uint16_t* x, uint16_t* y) const
{
    if (!x || !y || m_image.isNull() || imageW < 2 || imageH < 2 || width() < 2 || height() < 2) {
        return false;
    }
    QSize shown = m_fit ? m_image.size().scaled(size(), Qt::KeepAspectRatio) : m_image.size();
    if (!m_fit && (shown.width() > width() || shown.height() > height())) {
        shown = m_image.size().scaled(size(), Qt::KeepAspectRatio);
    }
    const int left = (width() - shown.width()) / 2;
    const int top = (height() - shown.height()) / 2;
    const int px = local.x() - left;
    const int py = local.y() - top;
    if (px < 0 || py < 0 || px >= shown.width() || py >= shown.height()) {
        return false;
    }
    *x = static_cast<uint16_t>(px * imageW / shown.width());
    *y = static_cast<uint16_t>(py * imageH / shown.height());
    return true;
}

void DeskPicture::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.fillRect(rect(), QColor("#111111"));
    if (m_image.isNull()) {
        return;
    }
    QSize shown = m_fit ? m_image.size().scaled(size(), Qt::KeepAspectRatio) : m_image.size();
    if (!m_fit && (shown.width() > width() || shown.height() > height())) {
        shown = m_image.size().scaled(size(), Qt::KeepAspectRatio);
    }
    const QPoint topLeft((width() - shown.width()) / 2, (height() - shown.height()) / 2);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, shown.width() < m_image.width());
    painter.drawImage(QRect(topLeft, shown), m_image);
}

void DeskPicture::mousePressEvent(QMouseEvent* event)
{
    setFocus();
    uint8_t bit = 1;
    if (event->button() == Qt::RightButton) {
        bit = 2;
    } else if (event->button() == Qt::MiddleButton) {
        bit = 4;
    }
    m_owner->sendMouse(event->pos(), static_cast<uint8_t>(InputMsg::Action::ActionPress), bit, 0);
}

void DeskPicture::mouseReleaseEvent(QMouseEvent* event)
{
    uint8_t bit = 1;
    if (event->button() == Qt::RightButton) {
        bit = 2;
    } else if (event->button() == Qt::MiddleButton) {
        bit = 4;
    }
    m_owner->sendMouse(event->pos(), static_cast<uint8_t>(InputMsg::Action::ActionRelease), bit, 0);
}

void DeskPicture::mouseMoveEvent(QMouseEvent* event)
{
    m_owner->sendMouse(event->pos(), static_cast<uint8_t>(InputMsg::Action::ActionMove), m_owner->m_buttons, 0);
}

void DeskPicture::wheelEvent(QWheelEvent* event)
{
    const int notches = event->angleDelta().y() / 120;
    if (notches == 0) {
        return;
    }
    m_owner->sendMouse(event->position().toPoint(), static_cast<uint8_t>(InputMsg::Action::ActionMove), 0, static_cast<int16_t>(notches));
}

DeskView::DeskView(ControlSession* session, const QString& deviceId, const QString& code, int quality, QWidget* parent)
    : QWidget(parent)
    , m_session(session)
    , m_deviceId(deviceId)
    , m_code(code)
    , m_picture(0)
    , m_status(0)
    , m_stats(0)
    , m_qualityBox(0)
    , m_monitors(0)
    , m_timer(0)
    , m_panel(0)
    , m_files(0)
    , m_dirEdit(0)
    , m_chatLog(0)
    , m_chatEdit(0)
    , m_seenPixels(0)
    , m_seenPicture(0)
    , m_seenDir(0)
    , m_seenChat(0)
    , m_bytesMark(0)
    , m_frameMark(0)
    , m_statMs(0)
    , m_openedMs(QDateTime::currentMSecsSinceEpoch())
    , m_buttons(0)
    , m_asked(false)
    , m_fit(true)
    , m_fellBack(false)
    , m_quality(quality < 0 || quality > 3 ? 2 : quality)
    , m_imageW(0)
    , m_imageH(0)
    , m_fps(0)
    , m_kbps(0)
    , m_fileId(1)
{
    setWindowTitle(QString::fromUtf8("远程会话"));
    resize(1280, 780);
    setFocusPolicy(Qt::StrongFocus);

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    QWidget* bar = new QWidget(this);
    bar->setStyleSheet("background:#FFFFFF;border-bottom:1px solid #E8E8E8;");
    QHBoxLayout* tools = new QHBoxLayout(bar);
    tools->setContentsMargins(10, 6, 10, 6);
    tools->setSpacing(6);
    m_status = new QLabel(QString::fromUtf8("正在连接 %1").arg(deviceId), bar);
    m_status->setStyleSheet("color:#262626;font-weight:600;background:transparent;");
    m_qualityBox = new QComboBox(bar);
    m_qualityBox->addItem(QString::fromUtf8("流畅"), 0);
    m_qualityBox->addItem(QString::fromUtf8("均衡"), 1);
    m_qualityBox->addItem(QString::fromUtf8("高清"), 2);
    m_qualityBox->addItem(QString::fromUtf8("原画"), 3);
    m_qualityBox->setCurrentIndex(m_quality);
    QObject::connect(m_qualityBox, QOverload<int>::of(&QComboBox::currentIndexChanged), [this](int index) {
        m_quality = index;
        m_fellBack = false;
        subscribeNow();
    });
    QPushButton* fit = new QPushButton(QString::fromUtf8("适应"), bar);
    QPushButton* one = new QPushButton(QString::fromUtf8("1:1"), bar);
    QObject::connect(fit, &QPushButton::clicked, [this]() { m_fit = true; m_picture->setFit(true); });
    QObject::connect(one, &QPushButton::clicked, [this]() { m_fit = false; m_picture->setFit(false); });
    QPushButton* full = new QPushButton(QString::fromUtf8("全屏"), bar);
    QObject::connect(full, &QPushButton::clicked, [this]() {
        if (isFullScreen()) {
            showNormal();
        } else {
            showFullScreen();
        }
    });
    m_monitors = new QComboBox(bar);
    m_monitors->addItem(QString::fromUtf8("屏幕 1"), 0);
    QObject::connect(m_monitors, QOverload<int>::of(&QComboBox::currentIndexChanged), [this](int index) {
        if (m_peerId.isEmpty() || !m_session || index < 0) {
            return;
        }
        ConfigMsg cfg;
        cfg.share = 1;
        cfg.monitor = static_cast<uint8_t>(m_monitors->itemData(index).toInt());
        m_session->pushConfig(m_peerId.toUtf8().constData(), cfg);
        subscribeNow();
    });
    QPushButton* cad = new QPushButton(QString::fromUtf8("Ctrl+Alt+Del"), bar);
    QObject::connect(cad, &QPushButton::clicked, [this]() {
        if (!m_peerId.isEmpty() && m_session) {
            m_session->sendSpecial(m_peerId.toUtf8().constData(), static_cast<uint8_t>(SpecialMsg::Kind::KindCad));
        }
    });
    QPushButton* winKey = new QPushButton(QString::fromUtf8("Win"), bar);
    QObject::connect(winKey, &QPushButton::clicked, [this]() {
        if (!m_peerId.isEmpty() && m_session) {
            m_session->sendSpecial(m_peerId.toUtf8().constData(), static_cast<uint8_t>(SpecialMsg::Kind::KindWin));
        }
    });
    QPushButton* clip = new QPushButton(QString::fromUtf8("剪贴板"), bar);
    QObject::connect(clip, &QPushButton::clicked, [this]() { sendClip(); });
    QPushButton* files = new QPushButton(QString::fromUtf8("文件"), bar);
    QObject::connect(files, &QPushButton::clicked, [this]() { togglePanel(true); });
    QPushButton* chat = new QPushButton(QString::fromUtf8("聊天"), bar);
    QObject::connect(chat, &QPushButton::clicked, [this]() { togglePanel(false); });
    QPushButton* shot = new QPushButton(QString::fromUtf8("截图"), bar);
    QObject::connect(shot, &QPushButton::clicked, [this]() { shoot(); });
    QPushButton* power = new QPushButton(QString::fromUtf8("电源"), bar);
    QObject::connect(power, &QPushButton::clicked, [this, power]() {
        QMenu menu(power);
        QAction* lock = menu.addAction(QString::fromUtf8("锁屏"));
        QAction* logoff = menu.addAction(QString::fromUtf8("注销"));
        QAction* reboot = menu.addAction(QString::fromUtf8("重启"));
        QAction* shutdown = menu.addAction(QString::fromUtf8("关机"));
        QAction* pick = menu.exec(power->mapToGlobal(QPoint(0, power->height())));
        uint8_t action = 0;
        if (pick == lock) {
            action = 1;
        } else if (pick == logoff) {
            action = 2;
        } else if (pick == reboot) {
            action = 3;
        } else if (pick == shutdown) {
            action = 4;
        }
        if (action == 0 || m_peerId.isEmpty() || !m_session) {
            return;
        }
        if (QMessageBox::question(this, windowTitle(), pick->text() + QString::fromUtf8("对方这台电脑？")) != QMessageBox::Yes) {
            return;
        }
        std::string err;
        m_session->post(m_peerId.toUtf8().constData(), Messages::packPower(action, &err));
    });
    QPushButton* hang = new QPushButton(QString::fromUtf8("断开"), bar);
    hang->setStyleSheet("QPushButton{background:#FF4D4F;color:#FFFFFF;border:none;border-radius:4px;padding:4px 10px;}");
    QObject::connect(hang, &QPushButton::clicked, [this]() { close(); });
    tools->addWidget(m_status);
    tools->addSpacing(8);
    tools->addWidget(m_qualityBox);
    tools->addWidget(fit);
    tools->addWidget(one);
    tools->addWidget(full);
    tools->addWidget(m_monitors);
    tools->addWidget(cad);
    tools->addWidget(winKey);
    tools->addWidget(clip);
    tools->addWidget(files);
    tools->addWidget(chat);
    tools->addWidget(shot);
    tools->addWidget(power);
    tools->addStretch(1);
    tools->addWidget(hang);

    m_picture = new DeskPicture(this, this);
    m_panel = new QWidget(this);
    m_panel->setFixedWidth(300);
    m_panel->setVisible(false);
    m_panel->setStyleSheet("background:#FFFFFF;border-left:1px solid #E8E8E8;");
    QVBoxLayout* side = new QVBoxLayout(m_panel);
    side->setContentsMargins(10, 10, 10, 10);
    QHBoxLayout* dirRow = new QHBoxLayout();
    m_dirEdit = new QLineEdit(m_panel);
    m_dirEdit->setPlaceholderText(QString::fromUtf8("远端路径，例如 C:\\"));
    QPushButton* goDir = new QPushButton(QString::fromUtf8("打开"), m_panel);
    QObject::connect(goDir, &QPushButton::clicked, [this]() {
        m_dir = m_dirEdit->text();
        askDir();
    });
    QObject::connect(m_dirEdit, &QLineEdit::returnPressed, [this]() {
        m_dir = m_dirEdit->text();
        askDir();
    });
    dirRow->addWidget(m_dirEdit);
    dirRow->addWidget(goDir);
    m_files = new QListWidget(m_panel);
    QObject::connect(m_files, &QListWidget::itemDoubleClicked, [this](QListWidgetItem* item) {
        if (!item) {
            return;
        }
        if (item->data(Qt::UserRole).toString() == "F") {
            downloadCurrent();
        } else {
            enterDir(item->text(), true);
        }
    });
    QHBoxLayout* fileBtns = new QHBoxLayout();
    QPushButton* up = new QPushButton(QString::fromUtf8("上级"), m_panel);
    QPushButton* down = new QPushButton(QString::fromUtf8("下载"), m_panel);
    QPushButton* upload = new QPushButton(QString::fromUtf8("上传"), m_panel);
    QObject::connect(up, &QPushButton::clicked, [this]() { enterDir(QString(), false); });
    QObject::connect(down, &QPushButton::clicked, [this]() { downloadCurrent(); });
    QObject::connect(upload, &QPushButton::clicked, [this]() { uploadFile(); });
    fileBtns->addWidget(up);
    fileBtns->addWidget(down);
    fileBtns->addWidget(upload);
    m_chatLog = new QPlainTextEdit(m_panel);
    m_chatLog->setReadOnly(true);
    m_chatLog->setMaximumHeight(160);
    m_chatEdit = new QLineEdit(m_panel);
    m_chatEdit->setPlaceholderText(QString::fromUtf8("发给对方"));
    QObject::connect(m_chatEdit, &QLineEdit::returnPressed, [this]() { sendChat(); });
    side->addLayout(dirRow);
    side->addWidget(m_files, 1);
    side->addLayout(fileBtns);
    side->addWidget(m_chatLog);
    side->addWidget(m_chatEdit);

    QHBoxLayout* stage = new QHBoxLayout();
    stage->setContentsMargins(0, 0, 0, 0);
    stage->setSpacing(0);
    stage->addWidget(m_picture, 1);
    stage->addWidget(m_panel);

    m_stats = new QLabel(this);
    m_stats->setStyleSheet("color:#8C8C8C;background:#FAFAFA;padding:4px 10px;border-top:1px solid #F0F0F0;");

    root->addWidget(bar);
    root->addLayout(stage, 1);
    root->addWidget(m_stats);

    m_timer = new QTimer(this);
    QObject::connect(m_timer, &QTimer::timeout, [this]() { tick(); });
    m_timer->start(33);
    m_statMs = QDateTime::currentMSecsSinceEpoch();
}

void DeskView::subscribeNow()
{
    if (m_peerId.isEmpty() || !m_session) {
        return;
    }
    SubscribeMsg full;
    full.stream = 1;
    full.enable = 1;
    full.edgeLock = static_cast<uint8_t>(RemoteConst::kEdgeLockFixed);
    full.codec = 4;
    if (m_quality == 0) {
        full.maxFps = 15;
        full.jpegQuality = 55;
        full.longEdge = 1280;
    } else if (m_quality == 1) {
        full.maxFps = 24;
        full.jpegQuality = 70;
        full.longEdge = 1600;
    } else if (m_quality == 3) {
        full.maxFps = 30;
        full.jpegQuality = 90;
        full.longEdge = static_cast<uint16_t>(RemoteConst::kNativeEdge);
    } else {
        full.maxFps = 30;
        full.jpegQuality = 82;
        full.longEdge = static_cast<uint16_t>(RemoteConst::kNativeEdge);
    }
    if (m_fellBack) {
        full.codec = 1;
    }
    m_session->subscribe(m_peerId.toUtf8().constData(), full);
}

void DeskView::showFrame(const QImage& image)
{
    if (image.isNull()) {
        return;
    }
    m_imageW = image.width();
    m_imageH = image.height();
    m_picture->setFrame(image);
}

void DeskView::tick()
{
    if (!m_session) {
        return;
    }
    const std::vector<ControlSession::Tile> tiles = m_session->tiles();
    const ControlSession::Tile* tile = 0;
    for (size_t i = 0; i < tiles.size(); ++i) {
        QString id = QString::fromUtf8(tiles[i].deviceId.c_str());
        id.remove(' ');
        if (tiles[i].online && id == m_deviceId) {
            tile = &tiles[i];
            break;
        }
    }
    if (!tile) {
        m_status->setText(QString::fromUtf8("等待 %1").arg(m_deviceId));
        return;
    }
    if (m_peerId != QString::fromUtf8(tile->peerId.c_str())) {
        m_peerId = QString::fromUtf8(tile->peerId.c_str());
        m_asked = false;
        m_openedMs = QDateTime::currentMSecsSinceEpoch();
        subscribeNow();
    }
    if (!m_asked && !tile->operating) {
        m_session->requestOperate(tile->peerId, m_code.isEmpty() ? static_cast<uint8_t>(AuthMethod::AuthMethodTrusted) : static_cast<uint8_t>(AuthMethod::AuthMethodCode),
            m_code.toUtf8().constData());
        m_asked = true;
    }
    if (m_monitors->count() != tile->monitors && tile->monitors > 0) {
        const int keep = m_monitors->currentIndex();
        m_monitors->blockSignals(true);
        m_monitors->clear();
        for (int i = 0; i < tile->monitors; ++i) {
            m_monitors->addItem(QString::fromUtf8("屏幕 %1").arg(i + 1), i);
        }
        m_monitors->setCurrentIndex(keep >= 0 && keep < m_monitors->count() ? keep : 0);
        m_monitors->blockSignals(false);
    }
    const QString state = tile->operating
        ? QString::fromUtf8("操作中")
        : QString::fromUtf8(tile->hint.c_str());
    m_status->setText(QString::fromUtf8("%1 · %2").arg(QString::fromUtf8(tile->name.c_str()), state));

    bool painted = false;
    if (tile->pixels && !tile->pixels->empty() && tile->pixelsSeq != m_seenPixels && tile->pixelsW > 0 && tile->pixelsH > 0) {
        m_seenPixels = tile->pixelsSeq;
        const QImage image = RemoteTheme::imageFromBgra(tile->pixels->data(), static_cast<int>(tile->pixels->size()),
            static_cast<int>(tile->pixelsW), static_cast<int>(tile->pixelsH));
        showFrame(image);
        painted = !image.isNull();
    } else if ((tile->codec == 1 || tile->codec == 0) && tile->pictureSeq != m_seenPicture && !tile->jpeg.empty()) {
        m_seenPicture = tile->pictureSeq;
        const QImage image = RemoteTheme::imageFromJpeg(tile->jpeg.data(), static_cast<int>(tile->jpeg.size()));
        showFrame(image);
        painted = !image.isNull();
    }
    if (!painted && tile->codec == 4 && tile->pictureSeq > 3 && m_seenPixels == 0 && !m_fellBack) {
        m_fellBack = true;
        subscribeNow();
    }
    if (m_imageW == 0 && !m_fellBack && QDateTime::currentMSecsSinceEpoch() - m_openedMs > 2500) {
        m_fellBack = true;
        subscribeNow();
    }
    if (tile->dirSeq != m_seenDir) {
        m_seenDir = tile->dirSeq;
        fillDir(QString::fromUtf8(tile->dirList.c_str()));
    }
    if (tile->chatSeq != m_seenChat && !tile->chatLine.empty()) {
        m_seenChat = tile->chatSeq;
        m_chatLog->appendPlainText(QString::fromUtf8(tile->chatLine.c_str()));
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (now - m_statMs >= 1000) {
        const uint64_t frames = tile->pictureSeq >= m_frameMark ? tile->pictureSeq - m_frameMark : 0;
        const uint64_t bytes = tile->bytesRx >= m_bytesMark ? tile->bytesRx - m_bytesMark : 0;
        m_fps = static_cast<int>(frames);
        m_kbps = static_cast<int>(bytes * 8 / 1000);
        m_frameMark = tile->pictureSeq;
        m_bytesMark = tile->bytesRx;
        m_statMs = now;
        const char* codec = "JPEG";
        if (tile->codec == 2) {
            codec = "H.264";
        } else if (tile->codec == 3) {
            codec = "原图";
        } else if (tile->codec == 4) {
            codec = "差分";
        }
        m_stats->setText(QString::fromUtf8("%1×%2  ·  %3  ·  %4 fps  ·  %5 kbps  ·  延迟 %6 ms")
            .arg(m_imageW)
            .arg(m_imageH)
            .arg(QString::fromUtf8(codec))
            .arg(m_fps)
            .arg(m_kbps)
            .arg(tile->rttMs < 0 ? QString::fromUtf8("—") : QString::number(tile->rttMs)));
    }
}

void DeskView::sendMouse(const QPoint& local, uint8_t action, uint8_t buttons, int16_t wheel)
{
    if (m_peerId.isEmpty() || !m_session) {
        return;
    }
    InputMsg msg;
    if (!m_picture->mapToRemote(local, m_imageW, m_imageH, &msg.x, &msg.y)) {
        return;
    }
    msg.action = action;
    msg.buttons = buttons;
    msg.down = action == static_cast<uint8_t>(InputMsg::Action::ActionPress) ? 1 : 0;
    msg.wheel = wheel;
    m_session->sendInput(m_peerId.toUtf8().constData(), msg);
    if (action == static_cast<uint8_t>(InputMsg::Action::ActionPress)) {
        m_buttons = static_cast<uint8_t>(m_buttons | buttons);
    } else if (action == static_cast<uint8_t>(InputMsg::Action::ActionRelease)) {
        m_buttons = static_cast<uint8_t>(m_buttons & ~buttons);
    }
}

void DeskView::sendKey(QKeyEvent* event, bool down)
{
    if (!event || event->isAutoRepeat() || m_peerId.isEmpty() || !m_session) {
        return;
    }
    if (QApplication::focusWidget() && QApplication::focusWidget() != m_picture && QApplication::focusWidget() != this) {
        return;
    }
    InputMsg msg;
    msg.action = down ? static_cast<uint8_t>(InputMsg::Action::ActionPress) : static_cast<uint8_t>(InputMsg::Action::ActionRelease);
    msg.vk = static_cast<uint16_t>(event->nativeVirtualKey());
    msg.down = down ? 1 : 0;
    m_session->sendInput(m_peerId.toUtf8().constData(), msg);
}

void DeskView::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_F11) {
        if (isFullScreen()) {
            showNormal();
        } else {
            showFullScreen();
        }
        return;
    }
    sendKey(event, true);
}

void DeskView::keyReleaseEvent(QKeyEvent* event)
{
    sendKey(event, false);
}

void DeskView::sendClip()
{
    if (m_peerId.isEmpty() || !m_session) {
        return;
    }
    const QString text = QApplication::clipboard()->text();
    if (text.isEmpty()) {
        return;
    }
    std::string err;
    m_session->post(m_peerId.toUtf8().constData(), Messages::packClipText(text.toUtf8().constData(), &err));
}

void DeskView::shoot()
{
    const QPixmap shot = m_picture->grab();
    if (shot.isNull()) {
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, QString::fromUtf8("保存截图"),
        QString::fromUtf8("远程截图.png"), QString::fromUtf8("PNG (*.png)"));
    if (!path.isEmpty()) {
        shot.save(path);
    }
}

void DeskView::togglePanel(bool files)
{
    m_panel->setVisible(true);
    if (files) {
        m_files->setFocus();
        if (m_dir.isEmpty()) {
            m_dir = "C:\\";
            m_dirEdit->setText(m_dir);
        }
        askDir();
    } else {
        m_chatEdit->setFocus();
    }
}

void DeskView::askDir()
{
    if (m_peerId.isEmpty() || !m_session) {
        return;
    }
    std::string err;
    m_session->post(m_peerId.toUtf8().constData(), Messages::packListDir(m_dir.toUtf8().constData(), &err));
}

void DeskView::fillDir(const QString& listing)
{
    m_files->clear();
    const QStringList lines = listing.split('\n', Qt::SkipEmptyParts);
    for (int i = 0; i < lines.size(); ++i) {
        const QStringList parts = lines.at(i).split('\t');
        if (parts.size() < 3) {
            continue;
        }
        if (parts.at(0) != "D" && parts.at(0) != "F" && parts.at(0) != "R") {
            continue;
        }
        const QString name = parts.at(2);
        QListWidgetItem* item = new QListWidgetItem(parts.at(0) == "F" ? name : name + QString::fromUtf8("/"), m_files);
        item->setData(Qt::UserRole, parts.at(0));
        item->setData(Qt::UserRole + 1, parts.at(1));
    }
}

void DeskView::enterDir(const QString& name, bool directory)
{
    if (!directory) {
        if (m_dir.size() < 4) {
            m_dir.clear();
        } else {
            int cut = m_dir.lastIndexOf('\\');
            if (cut <= 2) {
                m_dir = m_dir.left(3);
            } else {
                m_dir = m_dir.left(cut);
            }
        }
        m_dirEdit->setText(m_dir);
        askDir();
        return;
    }
    QString leaf = name;
    if (leaf.endsWith('/')) {
        leaf.chop(1);
    }
    if (m_dir.isEmpty()) {
        m_dir = leaf;
    } else if (m_dir.endsWith('\\')) {
        m_dir += leaf;
    } else {
        m_dir += "\\" + leaf;
    }
    if (m_dir.size() == 2 && m_dir.at(1) == ':') {
        m_dir += "\\";
    }
    m_dirEdit->setText(m_dir);
    askDir();
}

void DeskView::downloadCurrent()
{
    QListWidgetItem* item = m_files->currentItem();
    if (!item || item->data(Qt::UserRole).toString() != "F" || m_peerId.isEmpty() || !m_session) {
        return;
    }
    QString name = item->text();
    const QString local = QFileDialog::getSaveFileName(this, QString::fromUtf8("保存到本机"), name);
    if (local.isEmpty()) {
        return;
    }
    QString remote = m_dir.endsWith('\\') ? m_dir + name : m_dir + "\\" + name;
    const uint32_t id = m_fileId++;
    m_session->armDownload(m_peerId.toUtf8().constData(), id, local.toUtf8().constData(), item->data(Qt::UserRole + 1).toString().toULongLong());
    std::string err;
    m_session->post(m_peerId.toUtf8().constData(), Messages::packFileOpen(id, 1, remote.toUtf8().constData(),
        item->data(Qt::UserRole + 1).toString().toULongLong(), &err));
}

void DeskView::uploadFile()
{
    if (m_peerId.isEmpty() || !m_session || m_dir.isEmpty()) {
        return;
    }
    const QString local = QFileDialog::getOpenFileName(this, QString::fromUtf8("上传到远端"));
    if (local.isEmpty()) {
        return;
    }
    const QFileInfo info(local);
    QString remote = m_dir.endsWith('\\') ? m_dir + info.fileName() : m_dir + "\\" + info.fileName();
    const uint32_t id = m_fileId++;
    const std::string sha = m_session->armUpload(m_peerId.toUtf8().constData(), id, local.toUtf8().constData(), remote.toUtf8().constData());
    std::string err;
    m_session->post(m_peerId.toUtf8().constData(), Messages::packFileOpen(id, 0, remote.toUtf8().constData(),
        static_cast<uint64_t>(info.size()), &err, sha));
}

void DeskView::sendChat()
{
    const QString text = m_chatEdit->text().trimmed();
    if (text.isEmpty() || m_peerId.isEmpty() || !m_session) {
        return;
    }
    std::string err;
    m_session->post(m_peerId.toUtf8().constData(), Messages::packChat(QString::fromUtf8("我").toUtf8().constData(), text.toUtf8().constData(), &err, 0));
    m_chatLog->appendPlainText(QString::fromUtf8("我：") + text);
    m_chatEdit->clear();
}

}
