#include "menu/Widgets.h"

#include <imgui_internal.h>

#include <algorithm>
#include <cfloat>

namespace overlay {

static ImVector<ImRect> g_groupPanelLabels; // DAT_18016e950..58 in the original

void HelpText(const char* text)
{
    ImGui::Text("(?)");
    if (text && *text && ImGui::IsItemHovered()) {
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
        ImGui::TextUnformatted(text);
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

void HelpMarker(const char* text)
{
    ImGui::SameLine();
    HelpText(text);
}

void BeginGroupPanel(const char* name, const char* tooltip, const ImVec2& size)
{
    ImGui::PushID(name); // panels share labels such as "Enabled"
    ImGui::BeginGroup();
    const ImVec2 itemSpacing = ImGui::GetStyle().ItemSpacing;
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));

    const float frameHeight = ImGui::GetFrameHeight();
    ImGui::BeginGroup();

    ImVec2 effectiveSize = size;
    if (size.x < 0.0f)
        effectiveSize.x = ImGui::GetContentRegionAvail().x;
    ImGui::Dummy(ImVec2(effectiveSize.x, 0.0f));

    ImGui::Dummy(ImVec2(frameHeight * 0.5f, 0.0f));
    ImGui::SameLine(0.0f, 0.0f);
    ImGui::BeginGroup();
    ImGui::Dummy(ImVec2(frameHeight * 0.5f, 0.0f));
    ImGui::SameLine(0.0f, 0.0f);
    ImGui::TextUnformatted(name);
    ImVec2 labelMin = ImGui::GetItemRectMin();
    ImVec2 labelMax = ImGui::GetItemRectMax();
    if (tooltip) { // the original's addition: "(?)" 4 px after the title
        ImGui::SameLine(0.0f, 4.0f);
        HelpText(tooltip);
        labelMax = ImGui::GetItemRectMax();
    }
    ImGui::SameLine(0.0f, 0.0f);
    ImGui::Dummy(ImVec2(0.0f, frameHeight + itemSpacing.y));
    ImGui::BeginGroup();

    ImGui::PopStyleVar(2);

    ImGuiWindow* window = ImGui::GetCurrentWindow();
    window->ContentRegionRect.Max.x -= frameHeight * 0.5f;
    window->WorkRect.Max.x -= frameHeight * 0.5f;
    window->InnerRect.Max.x -= frameHeight * 0.5f;
    window->Size.x -= frameHeight;

    const float itemWidth = ImGui::CalcItemWidth();
    ImGui::PushItemWidth(std::max(0.0f, itemWidth - frameHeight));
    g_groupPanelLabels.push_back(ImRect(labelMin, labelMax));
}

void EndGroupPanel()
{
    ImGui::PopItemWidth();
    const ImVec2 itemSpacing = ImGui::GetStyle().ItemSpacing;
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));

    const float frameHeight = ImGui::GetFrameHeight();
    ImGui::EndGroup();
    ImGui::EndGroup();

    ImGui::SameLine(0.0f, 0.0f);
    ImGui::Dummy(ImVec2(frameHeight * 0.5f, 0.0f));
    ImGui::Dummy(ImVec2(0.0f, frameHeight - frameHeight * 0.5f - itemSpacing.y));

    ImGui::EndGroup();

    const ImVec2 itemMin = ImGui::GetItemRectMin();
    const ImVec2 itemMax = ImGui::GetItemRectMax();
    ImRect labelRect = g_groupPanelLabels.back();
    g_groupPanelLabels.pop_back();

    const ImVec2 halfFrame(frameHeight * 0.25f * 0.5f, frameHeight * 0.5f);
    const ImRect frameRect(ImVec2(itemMin.x + halfFrame.x, itemMin.y + halfFrame.y),
                           ImVec2(itemMax.x - halfFrame.x, itemMax.y));
    labelRect.Min.x -= itemSpacing.x;
    labelRect.Max.x += itemSpacing.x;

    // Draw the border four times, each clipped to one side of the title, leaving a gap for it.
    for (int i = 0; i < 4; ++i) {
        switch (i) {
        case 0: ImGui::PushClipRect(ImVec2(-FLT_MAX, -FLT_MAX), ImVec2(labelRect.Min.x, FLT_MAX), true); break;
        case 1: ImGui::PushClipRect(ImVec2(labelRect.Max.x, -FLT_MAX), ImVec2(FLT_MAX, FLT_MAX), true); break;
        case 2: ImGui::PushClipRect(ImVec2(labelRect.Min.x, -FLT_MAX), ImVec2(labelRect.Max.x, labelRect.Min.y), true); break;
        case 3: ImGui::PushClipRect(ImVec2(labelRect.Min.x, labelRect.Max.y), ImVec2(labelRect.Max.x, FLT_MAX), true); break;
        }
        ImGui::GetWindowDrawList()->AddRect(frameRect.Min, frameRect.Max,
                                            ImGui::ColorConvertFloat4ToU32(ImGui::GetStyleColorVec4(ImGuiCol_Border)),
                                            halfFrame.x);
        ImGui::PopClipRect();
    }

    ImGui::PopStyleVar(2);

    ImGuiWindow* window = ImGui::GetCurrentWindow();
    window->ContentRegionRect.Max.x += frameHeight * 0.5f;
    window->WorkRect.Max.x += frameHeight * 0.5f;
    window->InnerRect.Max.x += frameHeight * 0.5f;
    window->Size.x += frameHeight;

    ImGui::Dummy(ImVec2(0.0f, 0.0f));
    ImGui::EndGroup();
    ImGui::PopID();
}

DisabledScope::DisabledScope(bool disabled) : m_disabled(disabled)
{
    if (!m_disabled)
        return;
    ImGui::PushItemFlag(ImGuiItemFlags_Disabled, true);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
}

DisabledScope::~DisabledScope()
{
    if (!m_disabled)
        return;
    ImGui::PopItemFlag();
    ImGui::PopStyleVar(1);
}

DropDownMenu::DropDownMenu(std::string id, std::vector<Option> options, int selected, float widthInFontSizes,
                           std::string label)
    : m_id(std::move(id)), m_label(std::move(label)), m_options(std::move(options)), m_selected(selected),
      m_width(widthInFontSizes)
{
    SetSelected(selected);
}

void DropDownMenu::SetOptions(std::vector<Option> options)
{
    m_options = std::move(options);
    SetSelected(m_selected);
}

void DropDownMenu::SetSelected(int index)
{
    m_selected = m_options.empty() ? 0 : std::clamp(index, 0, static_cast<int>(m_options.size()) - 1);
}

bool DropDownMenu::Draw()
{
    if (!m_label.empty()) {
        ImGui::TextUnformatted(m_label.c_str());
        ImGui::SameLine();
    }
    bool changed = false;
    ImGui::PushID(this);
    if (m_width > 0.0f)
        ImGui::PushItemWidth(ImGui::GetFontSize() * m_width);
    const char* preview = m_options.empty() ? "" : m_options[m_selected].Name.c_str();
    if (ImGui::BeginCombo(m_id.c_str(), preview)) {
        for (int i = 0; i < static_cast<int>(m_options.size()); ++i) {
            if (ImGui::Selectable(m_options[i].Name.c_str(), i == m_selected) && i != m_selected) {
                m_selected = i;
                changed = true;
            }
            if (!m_options[i].Tooltip.empty())
                HelpMarker(m_options[i].Tooltip.c_str());
        }
        ImGui::EndCombo();
    }
    if (m_width > 0.0f)
        ImGui::PopItemWidth();
    ImGui::PopID();
    return changed;
}

} // namespace overlay
