/**
 * @file LicenseSource.cpp
 * @brief 基类只提供原因文案
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "LicenseSource.h"

namespace Vision {

LicenseSource::~LicenseSource() {}

std::string LicenseSource::reasonText(LicenseReason reason) const
{
    switch (reason) {
    case LicenseReason::LicenseOk: return "许可有效";
    case LicenseReason::LicenseMissing: return "没有许可证";
    case LicenseReason::LicenseBadSign: return "注册码签名不对";
    case LicenseReason::LicenseMachine: return "硬件与许可证不一致";
    case LicenseReason::LicenseProduct: return "不是本产品的许可证";
    case LicenseReason::LicenseExpired: return "许可证已过期";
    case LicenseReason::LicenseClock: return "系统时间被往回改";
    case LicenseReason::LicenseRecordsCleared: return "时间记录被清掉";
    case LicenseReason::LicenseDamaged: return "许可证文件已损坏";
    case LicenseReason::LicenseSaveFailed: return "无法保存许可证";
    case LicenseReason::LicenseNotAttached: return "硬件狗未接入";
    case LicenseReason::LicenseSerial: return "注册码序号不是更新的";
    }
    return "许可无效";
}

}
