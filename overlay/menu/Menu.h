#pragma once
// The Settings window (F1): pages on the left, the selected page on the right, Save below.

#include <functional>
#include <string>
#include <vector>

#include "core/Signal.h"

namespace overlay {

class Menu {
public:
    void AddSection(std::string name, std::function<void()> draw);
    void Draw();

    bool IsVisible() const { return m_visible; }
    void SetVisible(bool visible) { m_visible = visible; }
    void Toggle() { SetVisible(!m_visible); }
    void Select(int section) { m_selected = section; }

    Signal<> Save;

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

} // namespace overlay
