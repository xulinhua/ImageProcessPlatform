/**
 * @file DrawingLayer.cpp
 * @brief 绘制层：把设计态 ROI 挂到图层节点上，并做显隐和命中
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "DrawingLayer.h"

#include <HsCtrl/HsImageWindowTypes.h>

namespace HsCtrl {

// 建图层节点，Z 序取 LayerDrawing，画笔取 drawingStyle
DrawingLayer::DrawingLayer()
    : m_node(new LayerItem)
    , m_visible(true)
    , m_pen(HsCommData::GeomStyle::drawingStyle())
{
    m_node->setZValue(windowLayerZ(WindowLayer::LayerDrawing));
}

// 把视图缩放同步给全部图元
void DrawingLayer::setViewScale(qreal scale)
{
    QHash<QString, GraphicItem*>::iterator it = m_items.begin();
    for (; it != m_items.end(); ++it) {
        it.value()->setViewScale(scale);
    }
}

// 显隐图层节点
void DrawingLayer::setVisible(bool visible)
{
    m_node->setVisible(visible);
}

// 按 id 查图元，没有返回空
GraphicItem* DrawingLayer::find(const QString& id) const
{
    return m_items.value(id, nullptr);
}

// 已有同 id 则更新几何，否则新建挂到节点下
GraphicItem* DrawingLayer::upsert(const HsCommData::Graphic& g, qreal scale)
{
    const QString id = toQ(g.id);
    GraphicItem* item = m_items.value(id, nullptr);
    if (item) {
        item->setGraphic(g);
        return item;
    }
    item = new GraphicItem(g, m_node);
    item->setViewScale(scale);
    m_items.insert(id, item);
    return item;
}

// 删除并释放一个图元
void DrawingLayer::remove(const QString& id)
{
    GraphicItem* item = m_items.take(id);
    if (item) {
        delete item;
    }
}

// 删除全部图元
void DrawingLayer::clear()
{
    const QList<QString> ids = m_items.keys();
    for (int i = 0; i < ids.size(); ++i) {
        remove(ids[i]);
    }
}

// 命中测试：图层隐藏时返回空；先试 preferId，再按其余图元倒序试
GraphicItem* DrawingLayer::hit(const QPointF& scenePos, qreal tol, const QString& preferId) const
{
    if (!m_node->isVisible()) {
        return nullptr;
    }
    GraphicItem* selected = m_items.value(preferId, nullptr);
    if (selected && selected->hitShape(scenePos, tol)) {
        return selected;
    }
    QList<GraphicItem*> list = m_items.values();
    for (int i = list.size() - 1; i >= 0; --i) {
        if (list[i]->hitShape(scenePos, tol)) {
            return list[i];
        }
    }
    return nullptr;
}

// 图层节点
LayerItem* DrawingLayer::node() const
{
    return m_node;
}

// 图元表
QHash<QString, GraphicItem*>& DrawingLayer::items()
{
    return m_items;
}

// 图元表（只读）
const QHash<QString, GraphicItem*>& DrawingLayer::items() const
{
    return m_items;
}

// 可见性标志
bool& DrawingLayer::wantVisible()
{
    return m_visible;
}

// 画笔样式
HsCommData::GeomStyle& DrawingLayer::pen()
{
    return m_pen;
}

}  // namespace HsCtrl
