/**
 * @file ToolLibrary.cpp
 * @brief 实现按 ToolType 分组填充已注册的具体工具。父节点是类型，子节点是 toolName
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "ToolLibrary.h"
#include "ToolBase.h"
#include "CompositeMgr.h"
#include "ToolTreeIcons.h"
#include "IconAssets.h"
#include "QtConv.h"
#include "UiText.h"
#include <QColor>
#include <QSize>
#include <QStringList>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <vector>

namespace Vision {

namespace {

// 分类浅底色（与工具图标色系对应）
QColor categoryBadgeColor(ToolType ty)
{
    switch (ty) {
    case ToolType::Acquire: return QColor(0xE3, 0xF2, 0xFD);
    case ToolType::Preprocess: return QColor(0xE8, 0xF5, 0xE9);
    case ToolType::Locate: return QColor(0xF3, 0xE5, 0xF5);
    case ToolType::Detect: return QColor(0xFF, 0xEB, 0xEE);
    case ToolType::Logic: return QColor(0xE8, 0xEA, 0xF6);
    case ToolType::Comm: return QColor(0xE0, 0xF2, 0xF1);
    case ToolType::RstProcess: return QColor(0xFF, 0xF3, 0xE0);
    case ToolType::Calib: return QColor(0xE1, 0xF5, 0xFE);
    case ToolType::Acquire3D: return QColor(0xE0, 0xF7, 0xFA);
    case ToolType::Prepare3D: return QColor(0xE8, 0xF5, 0xE9);
    case ToolType::Locate3D: return QColor(0xF3, 0xE5, 0xF5);
    case ToolType::Measure3D: return QColor(0xFF, 0xF8, 0xE1);
    case ToolType::Detect3D: return QColor(0xFF, 0xEB, 0xEE);
    case ToolType::Calib3D: return QColor(0xE1, 0xF5, 0xFE);
    case ToolType::Infer: return QColor(0xFC, 0xE4, 0xEC);
    case ToolType::Identify: return QColor(0xE0, 0xF2, 0xF1);
    }
    return QColor(0xEE, 0xEE, 0xEE);
}

// 工具库顶层大类：2D 工具、3D 工具、AI 工具
enum class ToolFamily {
    ToolFamily2D = 0,
    ToolFamily3D,
    ToolFamilyAi,
    ToolFamilyCount
};

// 按 ToolType 归入顶层大类。三维大类进 3D，深度学习进 AI，其余进 2D
ToolFamily toolFamilyOf(ToolType ty)
{
    switch (ty) {
    case ToolType::Acquire3D:
    case ToolType::Prepare3D:
    case ToolType::Locate3D:
    case ToolType::Measure3D:
    case ToolType::Detect3D:
    case ToolType::Calib3D:
        return ToolFamily::ToolFamily3D;
    case ToolType::Infer:
        return ToolFamily::ToolFamilyAi;
    default:
        return ToolFamily::ToolFamily2D;
    }
}

// 顶层大类显示名
const char* toolFamilyTitle(ToolFamily fam)
{
    switch (fam) {
    case ToolFamily::ToolFamily3D: return "3D工具";
    case ToolFamily::ToolFamilyAi: return "AI工具";
    default:           return "2D工具";
    }
}

// 顶层大类底色
QColor toolFamilyBadgeColor(ToolFamily fam)
{
    switch (fam) {
    case ToolFamily::ToolFamily3D: return QColor(0xE0, 0xF7, 0xFA);
    case ToolFamily::ToolFamilyAi: return QColor(0xFC, 0xE4, 0xEC);
    default:           return QColor(0xE3, 0xF2, 0xFD);
    }
}

// 顶层大类图标键
int toolFamilyIconKey(ToolFamily fam)
{
    switch (fam) {
    case ToolFamily::ToolFamily3D: return static_cast<int>(ToolTreeIconKey::ToolTreeIconLocate);
    case ToolFamily::ToolFamilyAi: return static_cast<int>(ToolTreeIconKey::ToolTreeIconDetect);
    default:           return static_cast<int>(ToolTreeIconKey::ToolTreeIconCamera);
    }
}
} // namespace

// 按 ToolType 填父节点，再把每个已注册具体工具挂到对应类型下
void fillRegisteredToolTree(QTreeWidget* lib, bool withFlowStructure)
{
    if (!lib) {
        return;
    }
    lib->clear();
    lib->setIconSize(QSize(20, 20));
    const int nType = toolTypeCount();
    const int nShow = toolTypeDisplayCount();
    std::vector<QTreeWidgetItem*> cats;
    cats.resize(static_cast<size_t>(nType), 0);
    // 顶层先放 2D 工具、3D 工具、AI 工具三个大类
    QTreeWidgetItem* fams[ToolFamily::ToolFamilyCount] = { 0, 0, 0 };
    for (int f = 0; f < static_cast<int>(ToolFamily::ToolFamilyCount); ++f) {
        const ToolFamily fam = static_cast<ToolFamily>(f);
        QTreeWidgetItem* fi = new QTreeWidgetItem(
            lib, QStringList(T(toolFamilyTitle(fam))));
        fi->setIcon(0, badgeVisionIcon(toolTreeIcon(toolFamilyIconKey(fam)), toolFamilyBadgeColor(fam), 20));
        fams[f] = fi;
    }

    for (int i = 0; i < nShow; ++i) {
        const ToolType ty = toolTypeDisplayAt(i);
        const int idx = toolTypeToInt(ty);
        if (idx < 0 || idx >= nType) {
            continue;
        }
        QTreeWidgetItem* cat = new QTreeWidgetItem(
            fams[static_cast<int>(toolFamilyOf(ty))], QStringList(QString::fromUtf8(toolTypeTitle(ty).c_str())));
        const int key = toolTreeIconKeyForType(ty);
        const QIcon raw = toolTreeIcon(key);
        cat->setIcon(0, badgeVisionIcon(raw, categoryBadgeColor(ty), 20));
        cats[static_cast<size_t>(idx)] = cat;
    }

    // 具体工具：UserRole 存 toolName，提示里带版本和描述
    const std::vector<ToolBase*> tools = ToolRegistry::instance().all();
    for (int i = 0; i < static_cast<int>(tools.size()); ++i) {
        const ToolDesc d = tools[static_cast<size_t>(i)]->desc();
        const int ty = toolTypeToInt(d.type);
        if (ty < 0 || ty >= nType || !cats[static_cast<size_t>(ty)]) {
            continue;
        }
        QTreeWidgetItem* it = new QTreeWidgetItem(cats[static_cast<size_t>(ty)], QStringList(qs(d.displayName)));
        it->setData(0, Qt::UserRole, qs(d.toolName));
        it->setIcon(0, toolTreeIconForName(qs(d.toolName), toolTreeIconKeyForType(d.type)));
        QString tip = qs(d.toolName) + QLatin1String("  v") + qs(d.version);
        if (!d.description.empty()) {
            tip += QLatin1Char('\n') + qs(d.description);
        }
        it->setToolTip(0, tip);
    }
    // 流程结构节点，UserRole 为 group.parallel / group.if / group.loop
    if (withFlowStructure) {
        QTreeWidgetItem* st = new QTreeWidgetItem(lib, QStringList(T("流程结构")));
        st->setIcon(0, badgeVisionIcon(toolTreeIcon(static_cast<int>(ToolTreeIconKey::ToolTreeIconParallel)), QColor(0xE3, 0xF2, 0xFD), 20));
        QTreeWidgetItem* pg = new QTreeWidgetItem(st, QStringList(T("并行组")));
        pg->setData(0, Qt::UserRole, QLatin1String("group.parallel"));
        pg->setIcon(0, toolTreeIcon(static_cast<int>(ToolTreeIconKey::ToolTreeIconParallel)));
        QTreeWidgetItem* ig = new QTreeWidgetItem(st, QStringList(T("条件组 If/Else")));
        ig->setData(0, Qt::UserRole, QLatin1String("group.if"));
        ig->setIcon(0, toolTreeIcon(static_cast<int>(ToolTreeIconKey::ToolTreeIconIf)));
        QTreeWidgetItem* lg = new QTreeWidgetItem(st, QStringList(T("循环组")));
        lg->setData(0, Qt::UserRole, QLatin1String("group.loop"));
        lg->setIcon(0, toolTreeIcon(static_cast<int>(ToolTreeIconKey::ToolTreeIconBranch)));
    }
    // 组合工具按作用域分两类，UserRole 为 composite:作用域:id
    QTreeWidgetItem* libCat = new QTreeWidgetItem(lib, QStringList(QString::fromUtf8("独立组合工具")));
    QTreeWidgetItem* solCat = new QTreeWidgetItem(lib, QStringList(QString::fromUtf8("项目组合工具")));
    const std::vector<CompositeDef*> defs = CompositeMgr::instance().all();
    for (size_t i = 0; i < defs.size(); ++i) {
        if (!defs[i]) {
            continue;
        }
        QTreeWidgetItem* parent = defs[i]->scope == CompositeScope::CompositeLibrary ? libCat : solCat;
        QTreeWidgetItem* it = new QTreeWidgetItem(parent, QStringList(qs(defs[i]->name)));
        const QString key = QLatin1String("composite:")
            + QString::number(static_cast<int>(defs[i]->scope))
            + QLatin1Char(':')
            + qs(defs[i]->id.toString());
        it->setData(0, Qt::UserRole, key);
    }
    lib->expandAll();
}

}
