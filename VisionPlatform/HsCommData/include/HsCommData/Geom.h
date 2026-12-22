/**
 * @file Geom.h
 * @brief Integer pixel rect. right/bottom are inclusive.
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#ifndef HSCOMMDATA_GEOM_H
#define HSCOMMDATA_GEOM_H

#include <HsCommData/HsCommDataExport.h>

#include <cstdint>

namespace HsCommData {

/**
 * @class Point_
 * @brief 图像平面上的点或矢量。x 为列，y 为行，向下为正
 * 平台几何用 Point2d（double）。整型、单精度只在像素下标或对接外部库时用。
 */
template<typename T>
struct Point_ {
    T x; ///< 列，向右为正
    T y; ///< 行，向下为正

    /** @brief 原点 */
    Point_() : x(0), y(0) {}
    /**
     * @brief 指定坐标
     * @param x_ 列
     * @param y_ 行
     */
    Point_(T x_, T y_) : x(x_), y(y_) {}
    /**
     * @brief 从另一种数值类型转换。显式，避免和 double 运算混用
     */
    template<typename U>
    explicit Point_(const Point_<U>& p)
        : x(static_cast<T>(p.x))
        , y(static_cast<T>(p.y))
    {
    }
};

typedef Point_<int> Point2i;       ///< 整型像素点
typedef Point_<float> Point2f;     ///< 单精度点
typedef Point_<double> Point2d;     ///< 平台使用的亚像素点

/**
 * @class Box2
 * @brief 轴对齐的浮点矩形。(x, y) 为左上角，w、h 为宽高，右边为 x + w
 */
struct HSCOMMDATA_EXPORT Box2 {
    double x; ///< 左上角的列坐标
    double y; ///< 左上角的行坐标
    double w; ///< 宽度，单位像素
    double h; ///< 高度，单位像素

    Box2() : x(0.0), y(0.0), w(0.0), h(0.0) {} ///< 默认构造为空矩形，各分量均为 0
    /** @brief 按左上角与宽高构造 */
    Box2(double x_, double y_, double w_, double h_) : x(x_), y(y_), w(w_), h(h_) {}
};

/**
 * @class IRect
 * @brief 整数像素矩形。右边和下边的坐标包含在矩形内
 */
struct HSCOMMDATA_EXPORT IRect {
    int x;      ///< 左上角的列坐标
    int y;      ///< 左上角的行坐标
    int width;  ///< 宽度，单位像素
    int height; ///< 高度，单位像素

    IRect() : x(0), y(0), width(0), height(0) {} ///< 默认构造为空矩形，各分量均为 0
    /** @brief 按左上角与宽高构造 */
    IRect(int x_, int y_, int w_, int h_) : x(x_), y(y_), width(w_), height(h_) {}
};

/** @brief 两个点（向量）对应坐标相加 */
HSCOMMDATA_EXPORT Point2d operator+(const Point2d& a, const Point2d& b);
/** @brief 两个点（向量）对应坐标相减，即 a - b */
HSCOMMDATA_EXPORT Point2d operator-(const Point2d& a, const Point2d& b);
/** @brief 点的两个坐标同乘标量 s */
HSCOMMDATA_EXPORT Point2d operator*(const Point2d& a, double s);
/** @brief 把 b 的坐标原地加到 a 上，并返回 a */
HSCOMMDATA_EXPORT Point2d& operator+=(Point2d& a, const Point2d& b);
/** @brief 两个点（向量）的点积 a.x*b.x + a.y*b.y */
HSCOMMDATA_EXPORT double dot2(const Point2d& a, const Point2d& b);
/** @brief 两点之间的欧氏距离 */
HSCOMMDATA_EXPORT double dist2(const Point2d& a, const Point2d& b);

/** @brief 由两点构造矩形，宽或高为负时翻转到宽高非负 */
HSCOMMDATA_EXPORT Box2 fromPoints(const Point2d& a, const Point2d& b);
/** @brief 矩形左边的列坐标，即 box.x */
HSCOMMDATA_EXPORT double left(const Box2& box);
/** @brief 矩形上边的行坐标，即 box.y */
HSCOMMDATA_EXPORT double top(const Box2& box);
/** @brief 矩形右边的列坐标，开区间边界 x + w */
HSCOMMDATA_EXPORT double right(const Box2& box);
/** @brief 矩形下边的行坐标，开区间边界 y + h */
HSCOMMDATA_EXPORT double bottom(const Box2& box);
/** @brief 矩形宽度，单位像素，即 box.w */
HSCOMMDATA_EXPORT double width(const Box2& box);
/** @brief 矩形高度，单位像素，即 box.h */
HSCOMMDATA_EXPORT double height(const Box2& box);
/** @brief 矩形左上角点，坐标为 (x, y) */
HSCOMMDATA_EXPORT Point2d topLeft(const Box2& box);
/** @brief 矩形中心点，坐标为 (x + w/2, y + h/2) */
HSCOMMDATA_EXPORT Point2d center(const Box2& box);
/** @brief 宽或高不为正时返回 true，表示空矩形 */
HSCOMMDATA_EXPORT bool isEmpty(const Box2& box);
/** @brief 返回覆盖同一区域且宽高非负的矩形，宽或高为负时同时移动左上角 */
HSCOMMDATA_EXPORT Box2 normalized(const Box2& box);
/** @brief 把矩形原地平移 (dx, dy)，单位像素 */
HSCOMMDATA_EXPORT void translate(Box2& box, double dx, double dy);
/** @brief 同时包含两个矩形的最小外接矩形，其中一个为空时返回另一个 */
HSCOMMDATA_EXPORT Box2 united(const Box2& a, const Box2& b);

/**
 * @brief 由两个角点构造整数矩形，角点本身包含在矩形内，顺序颠倒时自动交换
 * @param x0 第一个角点的列坐标
 * @param y0 第一个角点的行坐标
 * @param x1 第二个角点的列坐标，包含在矩形内
 * @param y1 第二个角点的行坐标，包含在矩形内
 */
HSCOMMDATA_EXPORT IRect fromInclusive(int x0, int y0, int x1, int y1);
/** @brief 矩形左边的列坐标，即 rect.x */
HSCOMMDATA_EXPORT int left(const IRect& rect);
/** @brief 矩形上边的行坐标，即 rect.y */
HSCOMMDATA_EXPORT int top(const IRect& rect);
/** @brief 矩形右边的列坐标，包含在矩形内，即 x + width - 1 */
HSCOMMDATA_EXPORT int right(const IRect& rect);
/** @brief 矩形下边的行坐标，包含在矩形内，即 y + height - 1 */
HSCOMMDATA_EXPORT int bottom(const IRect& rect);
/** @brief 宽或高不为正时返回 true，表示空矩形 */
HSCOMMDATA_EXPORT bool isEmpty(const IRect& rect);
/** @brief 把整数矩形原地平移 (dx, dy)，单位像素 */
HSCOMMDATA_EXPORT void translate(IRect& rect, int dx, int dy);

/**
 * @class Pose2
 * @brief 平面刚体位姿。平移加转角。图像坐标：x 为列，y 为行，向下为正。
 * 先旋转再平移：p = R * p_local + t。转角内部为弧度，从 +x 转向 +y。对外用 ang、angDeg。
 */
struct HSCOMMDATA_EXPORT Pose2 {
    double tx;    ///< 平移，列方向，像素
    double ty;    ///< 平移，行方向，像素
    double angle; ///< 内部转角，弧度。正方向从 +x 转向 +y。对外用 ang、angDeg

    /** @brief 单位位姿：平移 0，转角 0 */
    Pose2();
    /**
     * @brief 指定平移和转角
     * @param tx 列方向平移
     * @param ty 行方向平移
     * @param angle 内部转角，弧度。正方向从 +x 转向 +y。对外用 ang、angDeg
     */
    Pose2(double tx, double ty, double angle);

    /** @brief 只旋转向量，不加平移 */
    Point2d rotate(const Point2d& v) const;
    /** @brief 把局部点变到图像：先旋转再加平移 */
    Point2d apply(const Point2d& p) const;
    /** @brief 逆位姿 */
    Pose2 inverse() const;
    /** @brief 内部转角，弧度 */
    double angRad() const;
    /** @brief 写入内部弧度 */
    void setAngRad(double rad);
    /** @brief 转角的度数，正方向与内部相同 */
    double angDeg() const;
    /** @brief 按度数写入，正方向与内部相同 */
    void setAngDeg(double deg);
    /** @brief 按系统角度单位和正方向读取 */
    double ang() const;
    /** @brief 按系统角度单位和正方向写入 */
    void setAng(double external);};

}

#endif
