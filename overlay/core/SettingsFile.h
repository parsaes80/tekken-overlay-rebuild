#pragma once
// Tekken8OverlaySettings.yaml: one section per mod, named by Mod::SettingsKey().

#include <yaml-cpp/yaml.h>

#include <mutex>
#include <string>

namespace overlay {

class SettingsFile {
public:
    explicit SettingsFile(std::wstring path);

    YAML::Node Section(const std::string& name);
    void Save();

private:
    std::wstring m_path;
    YAML::Node m_root;
    std::mutex m_mutex;
};

template <typename T>
T Get(const YAML::Node& node, const char* key, T fallback)
{
    try {
        if (node && node[key])
            return node[key].as<T>();
    } catch (const YAML::Exception&) {
    }
    return fallback;
}

} // namespace overlay
