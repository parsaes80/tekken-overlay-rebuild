#pragma once
// TekkenOverlayCommon::BusinessLayer::SettingsManager (ctor 0x1800461f0, Save 0x1800862b0).
// <DLL dir>\Tekken8OverlaySettings.yaml; each mod owns the top-level key named after its
// fully-qualified class, e.g. "TekkenOverlayCommon::BusinessLayer::FPSUnlocker".

#include <yaml-cpp/yaml.h>

#include <mutex>
#include <string>

namespace TekkenOverlayCommon::BusinessLayer {

class SettingsManager {
public:
    explicit SettingsManager(std::wstring path);

    YAML::Node Section(const std::string& name);
    YAML::Node Root() { return m_root; }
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

} // namespace TekkenOverlayCommon::BusinessLayer
