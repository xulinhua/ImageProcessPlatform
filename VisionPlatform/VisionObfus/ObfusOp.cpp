/**
 * @file ObfusOp.cpp
 * @brief 一条指令的四个字段
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "ObfusOp.h"

namespace Vision {

// 默认构造，操作码、目标寄存器和两个源操作数都置为 0
ObfusOp::ObfusOp()
    : m_code(0)
    , m_dest(0)
    , m_src0(0)
    , m_src1(0)
{
}

// 用给定的操作码、目标寄存器和两个源操作数构造一条指令
ObfusOp::ObfusOp(int code, int dest, int src0, int src1)
    : m_code(code)
    , m_dest(dest)
    , m_src0(src0)
    , m_src1(src1)
{
}

int ObfusOp::code() const
{
    return m_code;
}

int ObfusOp::dest() const
{
    return m_dest;
}

int ObfusOp::src0() const
{
    return m_src0;
}

int ObfusOp::src1() const
{
    return m_src1;
}

}
