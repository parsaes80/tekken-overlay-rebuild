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
    m_fontSize = m_fontSizeInput = Get(section, "FontSize", 20);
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
    ImGui::PushID(this);
    if (ImGui::Button("Apply")) {
        m_fontSize = std::clamp(m_fontSizeInput, 8, 72);
        m_fontSizeInput = m_fontSize;
        m_pending = true;
    }
    ImGui::PopID();
}

bool MenuFont::ApplyPendingChange()
{
    if (!m_pending)
        return false;
    m_pending = false;

    ImGuiIO& io = ImGui::GetIO();
    io.FontDefault = nullptr;
    if (m_enabled) {
        // ui.ttf next to the DLL if supplied, else Windows' Segoe UI, else ImGui's default.
        char windows[MAX_PATH] = {};
        GetWindowsDirectoryA(windows, MAX_PATH);
        const std::string candidates[] = {
            Paths::Narrow(Paths::Font()),
            std::string(windows) + "\\Fonts\\segoeui.ttf",
        };
        for (const std::string& path : candidates) {
            std::error_code error;
            if (!std::filesystem::exists(path, error))
                continue;
            if (ImFont* font = io.Fonts->AddFontFromFileTTF(path.c_str(), static_cast<float>(m_fontSize))) {
                io.FontDefault = font;
                break;
            }
        }
        if (!io.FontDefault)
            LOG_F(WARNING, "No UI font found (ui.ttf or Segoe UI); keeping ImGui's default font");
    }
    io.Fonts->Build();
    ImGui_ImplDX12_InvalidateDeviceObjects(); // font texture is recreated on the next NewFrame
    return true;
}

} // namespace overlay
