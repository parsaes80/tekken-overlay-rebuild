#include "BusinessLayer/SettingsManager.h"

#include <filesystem>
#include <fstream>

#include "Common/Log.h"

namespace TekkenOverlayCommon::BusinessLayer {

SettingsManager::SettingsManager(std::wstring path) : m_path(std::move(path))
{
    try {
        std::filesystem::path file(m_path);
        if (std::filesystem::exists(file))
            m_root = YAML::LoadFile(file.string());
    } catch (const std::exception& e) {
        LOG_F(ERROR, "Failed to load settings: %s", e.what());
    }
    if (!m_root.IsMap())
        m_root = YAML::Node(YAML::NodeType::Map);
}

YAML::Node SettingsManager::Section(const std::string& name)
{
    std::lock_guard lock(m_mutex);
    return m_root[name];
}

void SettingsManager::Save()
{
    std::lock_guard lock(m_mutex);
    YAML::Emitter out;
    out << m_root;
    std::ofstream(std::filesystem::path(m_path), std::ios::trunc) << out.c_str();
}

} // namespace TekkenOverlayCommon::BusinessLayer
