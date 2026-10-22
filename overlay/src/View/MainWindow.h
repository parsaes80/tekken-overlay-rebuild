#pragma once
// TekkenOverlayCommon::View::MainWindow (Draw 0x18003ea70). An ImGui window titled
// "Settings": a "navigation" list of sections on the left, a draggable "splitter", the
// selected section's "details" on the right and a "Save" button. Toggled with F1.

#include <functional>
#include <string>
#include <vector>

#include "Common/Signal.h"

namespace TekkenOverlayCommon::View {

class MainWindow {
public:
    void AddSection(std::string name, std::function<void()> draw);
    void Draw();

    bool IsVisible() const { return m_visible; }
    void SetVisible(bool visible);
    void Toggle() { SetVisible(!m_visible); }
    void Select(int section) { m_selected = section; }

    Signal<> Save;
    Signal<bool> VisibilityChanged;

private:
    struct Section {
        std::string Name;
        std::function<void()> Draw;
    };
    std::vector<Section> m_sections;
    int m_selected = 0;
    float m_navigationWidth = 0.0f;
    bool m_visible = false;
};

} // namespace TekkenOverlayCommon::View
