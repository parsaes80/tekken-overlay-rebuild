#include "mods/Console.h"

#include <imgui.h>

#include "core/SettingsFile.h"
#include "game/Unreal.h"

namespace overlay {

namespace Offsets = unreal::Offsets;

Console::Console(GameThread& gameThread) : m_gameThread(gameThread) {}

void Console::Load(const YAML::Node& section)
{
    SetEnabled(Get(section, "Enabled", false));
}

void Console::Save(YAML::Node section) const
{
    section["Enabled"] = m_enabled;
}

// CreateConsole 0x1800567d0 / DestroyConsole 0x1800565f0
void Console::SetEnabled(bool enabled)
{
    m_enabled = enabled;
    m_gameThread.Run([enabled] {
        void* viewport = unreal::GetGameViewport();
        if (!viewport)
            return;
        void*& console = unreal::Field<void*>(viewport, Offsets::ViewportConsole);
        if (!enabled) {
            console = nullptr;
            return;
        }
        if (!console)
            console = unreal::SpawnObject(unreal::FindClass("Console"), viewport);
    });
}

// AddConsoleModSettingsView (0x1800778c0)
void Console::DrawSettings()
{
    bool enabled = m_enabled;
    if (ImGui::Checkbox("Enable", &enabled))
        SetEnabled(enabled);
}

} // namespace overlay
