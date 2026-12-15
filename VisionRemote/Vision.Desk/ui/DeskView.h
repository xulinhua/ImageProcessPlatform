/**
 * @file DeskView.h
 * @brief 远程会话。画面、画质、键鼠、文件和聊天都在这个窗口
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef VISION_DESK_VIEW_H
#define VISION_DESK_VIEW_H

#include "ControlSession.h"

#include <QImage>
#include <QWidget>
#include <stdint.h>

class QComboBox;
class QKeyEvent;
class QLabel;
class QLineEdit;
class QListWidget;
class QMouseEvent;
class QPaintEvent;
class QPlainTextEdit;
class QPushButton;
class QTimer;
class QWheelEvent;

namespace Vision {

class ControlSession;

/**
 * @class DeskPicture
 * @brief 只画当前这一帧，并把鼠标坐标换算成远端像素
 */
class DeskView;

class DeskPicture : public QWidget {
public:
    DeskPicture(DeskView* owner, QWidget* parent = 0);
    void setFrame(const QImage& image);
    void setFit(bool fit);
    bool mapToRemote(const QPoint& local, int imageW, int imageH, uint16_t* x, uint16_t* y) const;

protected:
    void paintEvent(QPaintEvent* event);
    void mousePressEvent(QMouseEvent* event);
    void mouseReleaseEvent(QMouseEvent* event);
    void mouseMoveEvent(QMouseEvent* event);
    void wheelEvent(QWheelEvent* event);

private:
    DeskView* m_owner;
    QImage m_image;
    bool m_fit;
};

/**
 * @class DeskView
 * @brief 一台远端电脑的工作区
 */
class DeskView : public QWidget {
    friend class DeskPicture;
public:
    /**
     * @brief 绑定已经连上的会话
     * @param quality 0 流畅 1 均衡 2 高清 3 原画
     */
    DeskView(ControlSession* session, const QString& deviceId, const QString& code, int quality, QWidget* parent = 0);

protected:
    void keyPressEvent(QKeyEvent* event);
    void keyReleaseEvent(QKeyEvent* event);

private:
    void tick();
    void subscribeNow();
    void showFrame(const QImage& image);
    void sendMouse(const QPoint& local, uint8_t action, uint8_t buttons, int16_t wheel);
    void sendKey(QKeyEvent* event, bool down);
    void sendClip();
    void shoot();
    void askDir();
    void fillDir(const QString& listing);
    void enterDir(const QString& name, bool directory);
    void downloadCurrent();
    void uploadFile();
    void sendChat();
    void togglePanel(bool files);

    ControlSession* m_session;
    QString m_deviceId;
    QString m_code;
    QString m_peerId;
    DeskPicture* m_picture;
    QLabel* m_status;
    QLabel* m_stats;
    QComboBox* m_qualityBox;
    QComboBox* m_monitors;
    QTimer* m_timer;
    QWidget* m_panel;
    QListWidget* m_files;
    QLineEdit* m_dirEdit;
    QPlainTextEdit* m_chatLog;
    QLineEdit* m_chatEdit;
    QString m_dir;
    uint64_t m_seenPixels;
    uint64_t m_seenPicture;
    uint64_t m_seenDir;
    uint64_t m_seenChat;
    uint64_t m_bytesMark;
    uint64_t m_frameMark;
    qint64 m_statMs;
    qint64 m_openedMs;
    uint8_t m_buttons;
    bool m_asked;
    bool m_fit;
    bool m_fellBack;
    int m_quality;
    int m_imageW;
    int m_imageH;
    int m_fps;
    int m_kbps;
    uint32_t m_fileId;
};

}

#endif
