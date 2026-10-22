#include "View/MainWindow.h"

#include <imgui.h>

#include <algorithm>

namespace TekkenOverlayCommon::View {

void MainWindow::AddSection(std::string name, std::function<void()> draw)
{
    m_sections.push_back({ std::move(name), std::move(draw) });
}

void MainWindow::SetVisible(bool visible)
{
    if (m_visible == visible)
        return;
    m_visible = visible;
    VisibilityChanged.Emit(visible);
}

void MainWindow::Draw()
{
    if (!m_visible)
        return;

    const float fontSize = ImGui::GetFontSize();
    const ImVec2 size(fontSize * 64, fontSize * 36);
    const ImVec2 display = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos(ImVec2((display.x - size.x) * 0.5f, (display.y - size.y) * 0.5f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(size, ImGuiCond_FirstUseEver);

    if (ImGui::Begin("Settings", nullptr, 0)) {
        if (m_navigationWidth == 0.0f)
            m_navigationWidth = fontSize * 16;

        const float footer = ImGui::GetFrameHeightWithSpacing() + ImGui::GetStyle().ItemSpacing.y;
        const float height = ImGui::GetContentRegionAvail().y - footer;

        ImGui::BeginChild("navigation", ImVec2(m_navigationWidth, height), true);
        for (int i = 0; i < static_cast<int>(m_sections.size()); ++i) {
            const bool selected = i == m_selected;
            if (selected) {
                const ImVec4 green(0.0f, 0.4f, 0.0f, 1.0f);
                ImGui::PushStyleColor(ImGuiCol_Header, green);
                ImGui::PushStyleColor(ImGuiCol_HeaderHovered, green);
                ImGui::PushStyleColor(ImGuiCol_HeaderActive, green);
            }
            const std::string& name = m_sections[i].Name;
            if (ImGui::Selectable(name.empty() ? "null" : name.c_str(), selected))
                m_selected = i;
            if (selected)
                ImGui::PopStyleColor(3);
        }
        ImGui::EndChild();

        ImGui::SameLine();
        ImGui::InvisibleButton("splitter", ImVec2(8.0f, height));
        if (ImGui::IsItemActive())
            m_navigationWidth = std::clamp(m_navigationWidth + ImGui::GetIO().MouseDelta.x, 64.0f,
                                           ImGui::GetWindowContentRegionMax().x - 64.0f);
        if (ImGui::IsItemHovered() || ImGui::IsItemActive())
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);

        ImGui::SameLine();
        ImGui::BeginChild("details", ImVec2(0, height), true);
        if (m_selected < static_cast<int>(m_sections.size()))
            m_sections[m_selected].Draw();
        ImGui::EndChild();

        ImGui::Separator();
        if (ImGui::Button("Save"))
            Save.Emit();
    }
    ImGui::End();
}



} // namespace TekkenOverlayCommon::View
