/**
 * @file License.cpp
 * @brief 对外的复查接口和申请机接口。实现仍走内部的 SoftLicense
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "VisionLicense.h"
#include "VisionLicenseTool.h"
#include "SoftLicense.h"

namespace Vision {

class License::Impl {
public:
    SoftLicense core;
};

License::License()
    : m_impl(new Impl)
{
}

License::~License()
{
    delete m_impl;
}

LicenseReason License::open()
{
    return m_impl->core.open();
}

LicenseReason License::poll()
{
    return m_impl->core.poll();
}

std::string License::reasonText(LicenseReason reason) const
{
    return m_impl->core.reasonText(reason);
}

LicenseView License::view() const
{
    const LicenseInfo info = m_impl->core.describe();
    LicenseView out;
    out.licenseId = info.licenseId;
    out.until = info.until;
    out.perpetual = !info.licenseId.empty() && info.kind != LicenseKind::LicenseUntil;
    out.serial = info.serial;
    return out;
}

class LicenseTool::Impl {
public:
    SoftLicense core;
};

LicenseTool::LicenseTool()
    : m_impl(new Impl)
{
}

LicenseTool::~LicenseTool()
{
    delete m_impl;
}

std::string LicenseTool::requestCode() const
{
    return m_impl->core.requestCode();
}

LicenseReason LicenseTool::accept(const std::string& registrationCode)
{
    return m_impl->core.accept(registrationCode);
}

LicenseReason LicenseTool::open()
{
    return m_impl->core.open();
}

LicenseInfo LicenseTool::describe() const
{
    return m_impl->core.describe();
}

std::string LicenseTool::reasonText(LicenseReason reason) const
{
    return m_impl->core.reasonText(reason);
}

}
