/**
 * @file FactoryAccount.cpp
 * @brief 实现厂家账号。用户名和口令写在代码里，不进用户表
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "FactoryAccount.h"
#include "VpUtil.h"

namespace Vision {

namespace {

const char kLogin[] = "";
const char kPassword[] = "";

}

const char* FactoryAccount::loginName()
{
    return kLogin;
}

const char* FactoryAccount::password()
{
    return kPassword;
}

bool FactoryAccount::configured()
{
    return kLogin[0] != '\0' && kPassword[0] != '\0';
}

bool FactoryAccount::ownsName(const std::string& name)
{
    if (!configured()) {
        return false;
    }
    return vpLower(name) == vpLower(kLogin);
}

bool FactoryAccount::matches(const std::string& name, const std::string& password)
{
    return ownsName(name) && password == kPassword;
}

UserAccount FactoryAccount::account()
{
    UserAccount u;
    u.id = "factory";
    u.loginName = kLogin;
    u.displayName = roleTitle(UserRole::RoleFactory);
    u.role = UserRole::RoleFactory;
    u.enabled = true;
    return u;
}

}
