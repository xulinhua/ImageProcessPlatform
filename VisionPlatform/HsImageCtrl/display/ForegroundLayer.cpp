/**
 * @file ForegroundLayer.cpp
 * @brief 实现前景：drawInfo、信息条与 HUD开关
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "ForegroundLayer.h"
namespace HsCtrl {
// 构造前景层，默认启用 HUD 显示
ForegroundLayer::ForegroundLayer()
    : m_hud(true)
{
}
void ForegroundLayer::clearInfos()
{
    m_imageInfos.clear();
    m_windowInfos.clear();
}
void ForegroundLayer::clearInfos(DrawInfoSpace space)
{
    if (space == DrawInfoSpace::DrawInfoWindow) m_windowInfos.clear();
    else m_imageInfos.clear();
}

// HUD可见
bool& ForegroundLayer::hudVisible()
{
    return m_hud;
}

// HUD可见（只读）
bool ForegroundLayer::hudVisible() const
{
    return m_hud;
}

// 信息文本
QString& ForegroundLayer::infoText()
{
    return m_info;
}

// 信息文本（只读）
const QString& ForegroundLayer::infoText() const
{
    return m_info;
}

// 图像信息项
QVector<DrawInfoEntry>& ForegroundLayer::imageInfos()
{
    return m_imageInfos;
}

// 窗口信息项
QVector<DrawInfoEntry>& ForegroundLayer::windowInfos()
{
    return m_windowInfos;
}

}