#include "mods/NetworkLag.h"

#include <imgui.h>

#include <algorithm>

#include "core/Hook.h"
#include "core/SettingsFile.h"
#include "menu/Widgets.h"

namespace overlay {

struct InputLag; // Tekken8::Entities::InputLag
using InputLagHook = Hook<int(InputLag*, int), 0>;

NetworkLag::NetworkLag(void* inputLagGetter)
{
    if (!inputLagGetter)
        return;
    // The original replaces the getter outright while enabled (MH_EnableHook/MH_DisableHook).
    m_hook = std::make_shared<InputLagHook>(inputLagGetter,
                                            [this](InputLagHook::Function original, InputLag* self, int arg) {
                                                return m_enabled ? m_inputLag : original(self, arg);
                                            });
}

void NetworkLag::Load(const YAML::Node& section)
{
    m_enabled = Get(section, "Enabled", false);
    m_inputLag = Get(section, "InputLag", 0);
}

void NetworkLag::Save(YAML::Node section) const
{
    section["Enabled"] = m_enabled;
    section["InputLag"] = m_inputLag;
}

// NetworkLagView (0x1800582a0); the long description is the "Network Lag" panel's tooltip.
void NetworkLag::DrawSettings()
{
    DisabledScope unavailable(!m_hook);
    ImGui::Checkbox("Enabled", &m_enabled);
    DisabledScope disabled(!m_enabled);
    ImGui::Text("Input Lag: ");
    ImGui::SameLine(0.0f, 0.0f);
    ImGui::PushItemWidth(ImGui::GetFontSize() * 4.0f);
    if (ImGui::InputInt("##InputLag", &m_inputLag, 0, 0))
        m_inputLag = std::max(m_inputLag, 0);
    ImGui::PopItemWidth();
}

} // namespace overlay
