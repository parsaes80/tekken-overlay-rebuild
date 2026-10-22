#pragma once
// UI building blocks recovered from the original's View layer.
//   BeginGroupPanel / EndGroupPanel  0x180058480 / 0x180058810  (thedmd's group panel, ImGui
//                                    issue #1496, plus an optional "(?)" next to the title)
//   HelpMarker                       inline in every view: SameLine; Text("(?)"); tooltip wrapped at 35 em
//   DisabledScope                    PushItemFlag(ImGuiItemFlags_Disabled) + Alpha * 0.5
//   DropDownMenu                     TekkenOverlayCommon::View::GUI::DropDownMenu (draw 0x180079770)

#include <imgui.h>

#include <functional>
#include <string>
#include <vector>

namespace TekkenOverlayCommon::View {

void BeginGroupPanel(const char* name, const char* tooltip = nullptr, const ImVec2& size = ImVec2(-1.0f, 0.0f));
void EndGroupPanel();

// SameLine + "(?)" with a wrapped tooltip, as drawn after almost every control.
void HelpMarker(const char* text);
// Tooltip-only half of HelpMarker (no SameLine), for the "(?)" right after a label.
void HelpText(const char* text);

// Greys out and disables everything drawn while it is alive, like the original's
// PushItemFlag(ImGuiItemFlags_Disabled, true) + PushStyleVar(Alpha, Alpha * 0.5).
class DisabledScope {
public:
    explicit DisabledScope(bool disabled);
    ~DisabledScope();
    DisabledScope(const DisabledScope&) = delete;
    DisabledScope& operator=(const DisabledScope&) = delete;

private:
    bool m_disabled;
};

class DropDownMenu {
public:
    struct Option {
        std::string Name;
        std::string Tooltip;
    };

    // width <= 0 leaves the default item width.
    DropDownMenu(std::string id, std::vector<Option> options, int selected = 0, float widthInFontSizes = 0.0f,
                 std::string label = {});

    // Returns true when the user picked a different option.
    bool Draw();
    int Selected() const { return m_selected; }
    void SetSelected(int index);

private:
    std::string m_id;
    std::string m_label;
    std::vector<Option> m_options;
    int m_selected;
    float m_width;
};

} // namespace TekkenOverlayCommon::View
