#pragma once
// Menu building blocks: titled panels, "(?)" tooltips, disabled sections, drop-downs.

#include <imgui.h>

#include <functional>
#include <string>
#include <vector>

namespace overlay {

void BeginGroupPanel(const char* name, const char* tooltip = nullptr, const ImVec2& size = ImVec2(-1.0f, 0.0f));
void EndGroupPanel();

// SameLine + "(?)" with a wrapped tooltip, as drawn after almost every control.
void HelpMarker(const char* text);
// Tooltip-only half of HelpMarker (no SameLine), for the "(?)" right after a label.
void HelpText(const char* text);

// Greys out and disables everything drawn while it is alive.
class DisabledScope {
public:
    explicit DisabledScope(bool disabled);
    ~DisabledScope();
    DisabledScope(const DisabledScope&) = delete;
    DisabledScope& operator=(const DisabledScope&) = delete;

private:
    bool m_disabled;
};

constexpr float DropDownWidth = 16.0f; // in font sizes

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
    void SetOptions(std::vector<Option> options);

private:
    std::string m_id;
    std::string m_label;
    std::vector<Option> m_options;
    int m_selected;
    float m_width;
};

} // namespace overlay
