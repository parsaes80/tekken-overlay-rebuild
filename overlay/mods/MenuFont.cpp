#include "mods/MenuFont.h"

#include <windows.h>

#include <imgui.h>
#include <imgui_impl_dx12.h>

#include <algorithm>
#include <filesystem>
#include <string>

#include "core/Log.h"
#include "core/Paths.h"
#include "core/SettingsFile.h"
#include "menu/Widgets.h"

namespace overlay {

void MenuFont::Load(const YAML::Node& section)
{
    m_enabled = Get(section, "Enabled", false);
    m_fontSize = m_fontSizeInput = std::clamp(Get(section, "FontSize", 20), 8, 72);
    m_pending = true;
}

void MenuFont::Save(YAML::Node section) const
{
    section["Enabled"] = m_enabled;
    section["FontSize"] = m_fontSize;
}

// DefaultFontChangerView (0x18006d8c0)
void MenuFont::DrawSettings()
{
    if (ImGui::Checkbox("Enabled", &m_enabled))
        m_pending = true;
    DisabledScope disabled(!m_enabled);
    ImGui::Text("Tekken Overlay UI Font Size");
    HelpMarker("Allows to change font size of Tekken Overlay UI");
    ImGui::PushItemWidth(ImGui::GetFontSize() * 6.0f);
    ImGui::InputInt("##DefaultFontSizeInputInt", &m_fontSizeInput, 1, 100);
    ImGui::PopItemWidth();
    ImGui::SameLine();
    if (ImGui::Button("Apply")) {
        m_fontSize = std::clamp(m_fontSizeInput, 8, 72);
        m_fontSizeInput = m_fontSize;
        m_pending = true;
    }
}

void MenuFont::ApplyPendingChange()
{
    m_pending = false;
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->Clear();
    io.FontDefault = nullptr;
    if (m_enabled) {
        // Proton has no Segoe UI.
        char windows[MAX_PATH] = {};
        GetWindowsDirectoryA(windows, MAX_PATH);
        const std::string fonts = std::string(windows) + "\\Fonts\\";
        for (const std::string& path : { Paths::Narrow(Paths::Font()), fonts + "segoeui.ttf", fonts + "tahoma.ttf", fonts + "arial.ttf" }) {
            std::error_code error;
            if (!std::filesystem::exists(path, error))
                continue;
            if (io.Fonts->AddFontFromFileTTF(path.c_str(), static_cast<float>(m_fontSize))) {
                LOG_F(INFO, "Menu font: %s at %d px", path.c_str(), m_fontSize);
                break;
            }
        }
    }
    if (io.Fonts->Fonts.empty()) {
        ImFontConfig config;
        config.SizePixels = m_enabled ? static_cast<float>(m_fontSize) : 13.0f;
        io.Fonts->AddFontDefault(&config);
    }
    io.Fonts->Build();
    ImGui_ImplDX12_InvalidateDeviceObjects(); // font texture is recreated on the next NewFrame
}

} // namespace overlay
