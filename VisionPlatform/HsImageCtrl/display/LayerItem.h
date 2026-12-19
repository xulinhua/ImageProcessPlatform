/**
 * @file LayerItem.h
 * @brief 声明空内容的图层节点 LayerItem，作为 Stack 和 Drawing 图层中子图元的父节点
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef HSIMAGE_LAYERITEM_H
#define HSIMAGE_LAYERITEM_H

#include <QGraphicsItem>

namespace HsCtrl {

/**
 * @class LayerItem
 * @brief 空内容图层，只作 Stack / Drawing 的父节点（z=10 / z=20）
 */
class LayerItem : public QGraphicsItem {
public:
    /** @brief 无内容、不接收鼠标 */
    explicit LayerItem(QGraphicsItem* parent = 0)
        : QGraphicsItem(parent)
    {
        setFlag(QGraphicsItem::ItemHasNoContents, true);
        setAcceptedMouseButtons(Qt::NoButton);
    }

    /** @brief 空包围盒，子图元各自负责范围 */
    QRectF boundingRect() const override
    {
        return QRectF();
    }

    /** @brief 不画任何东西 */
    void paint(QPainter*, const QStyleOptionGraphicsItem*, QWidget*) override
    {
    }
};

}

#endif
