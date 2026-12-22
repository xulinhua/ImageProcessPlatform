/**
 * @file HardwareConfigStore.cpp
 * @brief 方案内硬件与仿真图源配置服务
 * @author Hoson
 *
 * @copyright Copyright (c) 2026 Hoson. All rights reserved.
 */

#include "HardwareConfigStore.h"
#include "Solution.h"
#include "Translate.h"
#include <algorithm>
#include <cstdio>

namespace Vision {

HardwareConfigStore::HardwareConfigStore(Solution* solution)
    : m_sol(solution)
{
}

std::vector<HardwareDevice>& HardwareConfigStore::devices()
{
    return m_sol->inventory;
}

const std::vector<HardwareDevice>& HardwareConfigStore::devices() const
{
    return m_sol->inventory;
}

std::vector<ImageSourceConfig>& HardwareConfigStore::imageSources()
{
    return m_sol->imageSources;
}

const std::vector<ImageSourceConfig>& HardwareConfigStore::imageSources() const
{
    return m_sol->imageSources;
}

HardwareDevice* HardwareConfigStore::findDevice(const ObjectId& id)
{
    return m_sol ? m_sol->findDevice(id) : 0;
}

const HardwareDevice* HardwareConfigStore::findDevice(const ObjectId& id) const
{
    return m_sol ? m_sol->findDevice(id) : 0;
}

ImageSourceConfig* HardwareConfigStore::findImageSource(const ObjectId& id)
{
    return m_sol ? m_sol->findImageSource(id) : 0;
}

const ImageSourceConfig* HardwareConfigStore::findImageSource(const ObjectId& id) const
{
    return m_sol ? m_sol->findImageSource(id) : 0;
}

bool HardwareConfigStore::isNameTaken(const std::string& name, const ObjectId& exceptId) const
{
    if (!m_sol) {
        return false;
    }
    for (size_t i = 0; i < m_sol->inventory.size(); ++i) {
        const HardwareDevice& d = m_sol->inventory[i];
        if (d.id != exceptId && d.name == name) {
            return true;
        }
    }
    for (size_t i = 0; i < m_sol->imageSources.size(); ++i) {
        const ImageSourceConfig& s = m_sol->imageSources[i];
        if (s.id != exceptId && s.name == name) {
            return true;
        }
    }
    return false;
}

std::string HardwareConfigStore::makeUniqueName(const std::string& base) const
{
    if (!isNameTaken(base)) {
        return base;
    }
    for (int n = 2; n < 10000; ++n) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%s_%d", base.c_str(), n);
        if (!isNameTaken(buf)) {
            return std::string(buf);
        }
    }
    return base + "_x";
}

bool HardwareConfigStore::addDevice(const HardwareDevice& device, std::string* err)
{
    if (!m_sol) {
        if (err) {
            *err = Translate::tr("方案无效");
        }
        return false;
    }
    if (device.name.empty()) {
        if (err) {
            *err = Translate::tr("名称不能为空");
        }
        return false;
    }
    if (isNameTaken(device.name, device.id)) {
        if (err) {
            *err = Translate::tr("名称已存在");
        }
        return false;
    }
    if (findDevice(device.id) || findImageSource(device.id)) {
        if (err) {
            *err = Translate::tr("设备 id 已存在");
        }
        return false;
    }
    HardwareDevice copy = device;
    copy.syncParamsFromSettings();
    m_sol->inventory.push_back(copy);
    m_sol->dirty = true;
    return true;
}

bool HardwareConfigStore::updateDevice(const HardwareDevice& device, std::string* err)
{
    HardwareDevice* cur = findDevice(device.id);
    if (!cur) {
        if (err) {
            *err = Translate::tr("设备不存在");
        }
        return false;
    }
    if (device.name.empty()) {
        if (err) {
            *err = Translate::tr("名称不能为空");
        }
        return false;
    }
    if (isNameTaken(device.name, device.id)) {
        if (err) {
            *err = Translate::tr("名称已存在");
        }
        return false;
    }
    *cur = device;
    cur->syncParamsFromSettings();
    m_sol->dirty = true;
    return true;
}

bool HardwareConfigStore::addImageSource(const ImageSourceConfig& source, std::string* err)
{
    if (!m_sol) {
        if (err) {
            *err = Translate::tr("方案无效");
        }
        return false;
    }
    if (source.name.empty()) {
        if (err) {
            *err = Translate::tr("名称不能为空");
        }
        return false;
    }
    if (isNameTaken(source.name, source.id)) {
        if (err) {
            *err = Translate::tr("名称已存在");
        }
        return false;
    }
    if (findDevice(source.id) || findImageSource(source.id)) {
        if (err) {
            *err = Translate::tr("图源 id 已存在");
        }
        return false;
    }
    m_sol->imageSources.push_back(source);
    m_sol->dirty = true;
    return true;
}

bool HardwareConfigStore::updateImageSource(const ImageSourceConfig& source, std::string* err)
{
    ImageSourceConfig* cur = findImageSource(source.id);
    if (!cur) {
        if (err) {
            *err = Translate::tr("图源不存在");
        }
        return false;
    }
    if (source.name.empty()) {
        if (err) {
            *err = Translate::tr("名称不能为空");
        }
        return false;
    }
    if (isNameTaken(source.name, source.id)) {
        if (err) {
            *err = Translate::tr("名称已存在");
        }
        return false;
    }
    *cur = source;
    m_sol->dirty = true;
    return true;
}

std::vector<ReferenceInfo> HardwareConfigStore::referencesOf(const ObjectId& id) const
{
    std::vector<ReferenceInfo> refs;
    if (!m_sol) {
        return refs;
    }
    for (size_t si = 0; si < m_sol->stations.size(); ++si) {
        const StationCfg& st = m_sol->stations[si];
        for (size_t ri = 0; ri < st.resources.size(); ++ri) {
            if (st.resources[ri].targetId == id) {
                ReferenceInfo info;
                info.type = Translate::tr("工站资源");
                info.location = st.name;
                info.usage = stationResourceRoleTitle(st.resources[ri].role);
                info.ownerId = st.id;
                refs.push_back(info);
            }
        }
        for (size_t bi = 0; bi < st.boundDevices.size(); ++bi) {
            if (st.boundDevices[bi].deviceId == id) {
                ReferenceInfo info;
                info.type = Translate::tr("工站绑定");
                info.location = st.name;
                info.usage = Translate::tr("boundDevices");
                info.ownerId = st.id;
                refs.push_back(info);
            }
        }
        for (size_t ji = 0; ji < st.jobs.size(); ++ji) {
            const JobCfg& job = st.jobs[ji];
            for (size_t ti = 0; ti < job.tools.size(); ++ti) {
                const ToolCfg& tool = job.tools[ti];
                if (tool.deviceId == id) {
                    ReferenceInfo info;
                    info.type = Translate::tr("工具");
                    info.location = st.name + " / " + job.name + " / " + tool.name;
                    info.usage = tool.toolName.empty() ? tool.name : tool.toolName;
                    info.ownerId = tool.id;
                    refs.push_back(info);
                }
            }
        }
    }
    return refs;
}

bool HardwareConfigStore::remove(const ObjectId& id, RemovePolicy policy, std::string* err)
{
    if (!m_sol) {
        if (err) {
            *err = Translate::tr("方案无效");
        }
        return false;
    }
    const std::vector<ReferenceInfo> refs = referencesOf(id);
    if (!refs.empty() && policy == RemovePolicy::RemoveRejectIfReferenced) {
        if (err) {
            *err = Translate::tr("仍有引用，无法删除");
        }
        return false;
    }
    for (size_t i = 0; i < m_sol->inventory.size(); ++i) {
        if (m_sol->inventory[i].id == id) {
            m_sol->inventory.erase(m_sol->inventory.begin() + static_cast<std::ptrdiff_t>(i));
            cleanupCameraScope(id);
            m_sol->dirty = true;
            return true;
        }
    }
    for (size_t i = 0; i < m_sol->imageSources.size(); ++i) {
        if (m_sol->imageSources[i].id == id) {
            m_sol->imageSources.erase(m_sol->imageSources.begin() + static_cast<std::ptrdiff_t>(i));
            m_sol->dirty = true;
            return true;
        }
    }
    if (err) {
        *err = Translate::tr("未找到设备或图源");
    }
    return false;
}

bool HardwareConfigStore::isCameraAllowedForStation(const StationCfg& station, const ObjectId& cameraId) const
{
    for (size_t i = 0; i < station.cameraScope.excludedCameraIds.size(); ++i) {
        if (station.cameraScope.excludedCameraIds[i] == cameraId) {
            return false;
        }
    }
    return true;
}

std::vector<ObjectId> HardwareConfigStore::allowedCamerasForStation(const StationCfg& station) const
{
    std::vector<ObjectId> out;
    if (!m_sol) {
        return out;
    }
    for (size_t i = 0; i < m_sol->inventory.size(); ++i) {
        const HardwareDevice& d = m_sol->inventory[i];
        if (d.kind != DeviceKind::DeviceCamera) {
            continue;
        }
        if (isCameraAllowedForStation(station, d.id)) {
            out.push_back(d.id);
        }
    }
    return out;
}

bool HardwareConfigStore::setCameraExcluded(StationCfg* station, const ObjectId& cameraId, bool excluded, std::string* err)
{
    if (!station) {
        if (err) {
            *err = Translate::tr("工站无效");
        }
        return false;
    }
    std::vector<ObjectId>& list = station->cameraScope.excludedCameraIds;
    const bool already = std::find(list.begin(), list.end(), cameraId) != list.end();
    if (excluded) {
        if (!already) {
            // 取消勾选前：若本工站工具仍引用，拒绝（调用方可先查 references）
            for (size_t ji = 0; ji < station->jobs.size(); ++ji) {
                for (size_t ti = 0; ti < station->jobs[ji].tools.size(); ++ti) {
                    if (station->jobs[ji].tools[ti].deviceId == cameraId) {
                        if (err) {
                            *err = Translate::tr("本工站仍有采集工具使用该相机");
                        }
                        return false;
                    }
                }
            }
            list.push_back(cameraId);
            station->cameraScope.customized = true;
            if (m_sol) {
                m_sol->dirty = true;
            }
        }
    } else if (already) {
        list.erase(std::remove(list.begin(), list.end(), cameraId), list.end());
        station->cameraScope.customized = true;
        if (m_sol) {
            m_sol->dirty = true;
        }
    }
    return true;
}

void HardwareConfigStore::cleanupCameraScope(const ObjectId& cameraId)
{
    if (!m_sol) {
        return;
    }
    for (size_t i = 0; i < m_sol->stations.size(); ++i) {
        std::vector<ObjectId>& list = m_sol->stations[i].cameraScope.excludedCameraIds;
        list.erase(std::remove(list.begin(), list.end(), cameraId), list.end());
    }
}

Solution* HardwareConfigStore::solution() const
{
    return m_sol;
}

}
