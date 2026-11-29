#include "mods/Watermark.h"

#include <imgui.h>

#include <algorithm>
#include <cfloat>
#include <random>

namespace overlay {

Watermark::Watermark(const GraphicsSettings& graphics) : m_graphics(graphics), m_names { "ParkourGrip", "CottonSock", "KulaGGin" }
{
    std::mt19937 random(std::random_device {}());
    std::shuffle(m_names.begin(), m_names.end(), random);
    // 0x180077bb0: "Tekken Overlay 7.5.11-8.3.00.00-2 [name, name, name]"
    m_text = "Tekken Overlay 7.5.11-8.3.00.00-2 [";
    for (size_t i = 0; i < m_names.size(); ++i)
        m_text += (i ? ", " : "") + m_names[i];
    m_text += "]";
}

// 0x180078c70 / 0x180078e70 (OLED variant: no shadow, slowly shifting colour)
void Watermark::DrawWatermark()
{
    ImFont* font = ImGui::GetFont() ? ImGui::GetFont() : ImGui::GetIO().Fonts->Fonts[0];
    const ImVec2 display = ImGui::GetMainViewport()->Size;
    const ImVec2 size = font->CalcTextSizeA(16.0f, FLT_MAX, FLT_MAX, m_text.c_str());
    const ImVec2 position(display.x * 0.5f - size.x * 0.5f, display.y - size.y);
    ImDrawList* drawList = ImGui::GetForegroundDrawList();
    const ImVec2 textPosition(position.x - 1.0f, position.y - 1.0f);

    if (!m_graphics.OLEDFix()) {
        ImGui::PushID("WatermarkShadow");
        drawList->AddText(font, 16.0f, position, IM_COL32(0, 0, 0, 255), m_text.c_str());
        ImGui::PopID();
        ImGui::PushID("WatermarkText");
        drawList->AddText(font, 16.0f, textPosition, IM_COL32_WHITE, m_text.c_str());
        ImGui::PopID();
        return;
    }

    const ImVec4 color(m_oledColor[0] / 255.0f, m_oledColor[1] / 255.0f, m_oledColor[2] / 255.0f, 1.0f);
    ImGui::PushID("WatermarkText");
    drawList->AddText(font, 16.0f, textPosition, ImGui::ColorConvertFloat4ToU32(color), m_text.c_str());
    ImGui::PopID();
    if (m_oledFrame % 100 == 0) {
        m_oledColor[0] = static_cast<int8_t>(m_oledColor[0] + 1);
        m_oledColor[1] = static_cast<int8_t>(m_oledColor[1] + 2);
        m_oledColor[2] = static_cast<int8_t>(m_oledColor[2] + 3);
    }
    ++m_oledFrame;
}

void Watermark::DrawSettings()
{
}

} // namespace overlay
