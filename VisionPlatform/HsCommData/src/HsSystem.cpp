/**
 * @file HsSystem.cpp
 * @brief 实现全局换算约定。单例，全进程共用
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include <HsCommData/HsSystem.h>
#include <HsCommData/HsException.h>

namespace HsCommData {

namespace {

// 枚举项取值是否落在该枚举里
bool enumOk(HsSystem::Param param, int value)
{
    switch (param) {
    case HsSystem::Param::ParamAngleUnit:
        return value == static_cast<int>(HsSystem::AngleUnit::UnitRadian) || value == static_cast<int>(HsSystem::AngleUnit::UnitDegree);
    case HsSystem::Param::ParamAngleDir:
        return value == static_cast<int>(HsSystem::AngleDir::DirCcw) || value == static_cast<int>(HsSystem::AngleDir::DirCw);
    case HsSystem::Param::ParamAngleZero:
        return value >= static_cast<int>(HsSystem::AngleZero::ZeroPosX) && value <= static_cast<int>(HsSystem::AngleZero::ZeroNegY);
    case HsSystem::Param::ParamLengthUnit:
        return value == static_cast<int>(HsSystem::LengthUnit::UnitMm) || value == static_cast<int>(HsSystem::LengthUnit::UnitM);
    case HsSystem::Param::ParamHand:
        return value == static_cast<int>(HsSystem::Handedness::HandRight) || value == static_cast<int>(HsSystem::Handedness::HandLeft);
    case HsSystem::Param::ParamAxisFrame:
        return value >= static_cast<int>(HsSystem::AxisFrame::FrameYUp) && value <= static_cast<int>(HsSystem::AxisFrame::FrameCam);
    case HsSystem::Param::ParamEulerOrder:
        return value >= static_cast<int>(HsSystem::EulerOrder::EulerZyx) && value <= static_cast<int>(HsSystem::EulerOrder::EulerGba);
    case HsSystem::Param::ParamExceptionMode:
        return value >= static_cast<int>(HsSystem::ExceptionMode::ExModeThrow) && value <= static_cast<int>(HsSystem::ExceptionMode::ExModeIgnore);
    case HsSystem::Param::ParamTol:
        return false;
    }
    return false;
}

// 参数和取值对不上
void failSystem()
{
    throw HsException("set_system", "参数或取值不符", HS_ERR_TYPE);
}

}

// 对外默认：度、逆时针
HsSystem::HsSystem()
{
    angleUnit = AngleUnit::UnitDegree;
    angleDir = AngleDir::DirCw;
    angleZero = AngleZero::ZeroPosX;
    lengthUnit = LengthUnit::UnitMm;
    hand = Handedness::HandRight;
    axisFrame = AxisFrame::FrameYUp;
    eulerOrder = EulerOrder::EulerZyx;
    tol = 1e-9;
    exceptionMode = ExceptionMode::ExModeThrow;
    exceptionCallback = nullptr;
}

// 全进程唯一一份
HsSystem& HsSystem::instance()
{
    static HsSystem system;
    return system;
}

// 用整数改枚举项
void set_system(HsSystem::Param param, int value)
{
    if (param == HsSystem::Param::ParamTol || !enumOk(param, value)) {
        failSystem();
    }
    HsSystem& system = HsSystem::instance();
    switch (param) {
    case HsSystem::Param::ParamAngleUnit:
        system.angleUnit = static_cast<HsSystem::AngleUnit>(value);
        break;
    case HsSystem::Param::ParamAngleDir:
        system.angleDir = static_cast<HsSystem::AngleDir>(value);
        break;
    case HsSystem::Param::ParamAngleZero:
        system.angleZero = static_cast<HsSystem::AngleZero>(value);
        break;
    case HsSystem::Param::ParamLengthUnit:
        system.lengthUnit = static_cast<HsSystem::LengthUnit>(value);
        break;
    case HsSystem::Param::ParamHand:
        system.hand = static_cast<HsSystem::Handedness>(value);
        break;
    case HsSystem::Param::ParamAxisFrame:
        system.axisFrame = static_cast<HsSystem::AxisFrame>(value);
        break;
    case HsSystem::Param::ParamEulerOrder:
        system.eulerOrder = static_cast<HsSystem::EulerOrder>(value);
        break;
    case HsSystem::Param::ParamExceptionMode:
        system.exceptionMode = static_cast<HsSystem::ExceptionMode>(value);
        break;
    case HsSystem::Param::ParamTol:
        break;
    }
}

// 改比较容差
void set_system(HsSystem::Param param, double value)
{
    if (param != HsSystem::Param::ParamTol || value < 0.0) {
        failSystem();
    }
    HsSystem::instance().tol = value;
}

// 读出枚举项
void get_system(HsSystem::Param param, int* value)
{
    if (!value || param == HsSystem::Param::ParamTol) {
        throw HsException("get_system", "参数或取值不符", HS_ERR_TYPE);
    }
    const HsSystem& system = HsSystem::instance();
    switch (param) {
    case HsSystem::Param::ParamAngleUnit:
        *value = static_cast<int>(system.angleUnit);
        break;
    case HsSystem::Param::ParamAngleDir:
        *value = static_cast<int>(system.angleDir);
        break;
    case HsSystem::Param::ParamAngleZero:
        *value = static_cast<int>(system.angleZero);
        break;
    case HsSystem::Param::ParamLengthUnit:
        *value = static_cast<int>(system.lengthUnit);
        break;
    case HsSystem::Param::ParamHand:
        *value = static_cast<int>(system.hand);
        break;
    case HsSystem::Param::ParamAxisFrame:
        *value = static_cast<int>(system.axisFrame);
        break;
    case HsSystem::Param::ParamEulerOrder:
        *value = static_cast<int>(system.eulerOrder);
        break;
    case HsSystem::Param::ParamExceptionMode:
        *value = static_cast<int>(system.exceptionMode);
        break;
    case HsSystem::Param::ParamTol:
        break;
    }
}

// 读出比较容差
void get_system(HsSystem::Param param, double* value)
{
    if (!value || param != HsSystem::Param::ParamTol) {
        throw HsException("get_system", "参数或取值不符", HS_ERR_TYPE);
    }
    *value = HsSystem::instance().tol;
}

// 设置异常回调
void set_system(HsSystem::ExceptionCallback callback)
{
    HsSystem::instance().exceptionCallback = callback;
}

// 读出异常回调
HsSystem::ExceptionCallback get_exception_callback()
{
    return HsSystem::instance().exceptionCallback;
}

}
