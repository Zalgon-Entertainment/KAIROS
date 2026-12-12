#pragma once

#include <array>
#include "vk_menu_hit.h"
#include "vk_ui.h"

namespace mkwvk {

inline void options_icon(ui::Ctx& c, int slot, ImVec2 m, float s, ImU32 ink) {
    const auto p = [&](float x, float y) { return m + ImVec2(x * s, y * s); };
    const float stroke = std::max(1.0f, 1.25f * s);
    const auto line = [&](float x0, float y0, float x1, float y1) { c.d->AddLine(p(x0, y0), p(x1, y1), ink, stroke); };
    switch (slot) {
    case 0: // Setup: three adjustment sliders
        for (int i = -1; i <= 1; ++i) {
            const float y = 5.0f * i;
            line(-7, y, 7, y);
            c.d->AddCircleFilled(p(3.0f * i, y), 1.65f * s, ink, 8);
        }
        break;
    case 1: // Graphics: display
        c.d->AddRect(p(-7, -6), p(7, 3), ink, 1.5f * s, stroke);
        line(0, 3, 0, 6);
        line(-3, 6, 3, 6);
        break;
    case 2: // Gameplay: play
        c.d->AddTriangle(p(-4, -6), p(6, 0), p(-4, 6), ink, stroke);
        break;
    case 3: // Controls: gamepad
        c.d->AddRect(p(-8, -5), p(8, 5), ink, 3 * s, stroke);
        line(-5, 0, -1, 0);
        line(-3, -2, -3, 2);
        c.d->AddCircleFilled(p(4, 0), s, ink, 6);
        break;
    case 4: // Debug: brackets and slash
        line(-4, -4, -8, 0);
        line(-8, 0, -4, 4);
        line(4, -4, 8, 0);
        line(8, 0, 4, 4);
        line(1.5f, -5, -1.5f, 5);
        break;
    }
}

struct OptionsTabFade {
    int current = -1;
    double changed = 0, last = -1;

    float update(int selected, double now, bool animate) {
        constexpr double duration = 0.12;
        if (!animate || last < 0 || now - last > 0.24)
            changed = now - duration;
        else if (selected != current)
            changed = now;
        current = selected;
        last = now;
        const float t = std::clamp(float((now - changed) / duration), 0.0f, 1.0f);
        return 0.65f + 0.35f * (t * (2 - t));
    }
};

template <size_t Tabs>
void draw_options_bar(ui::Ctx& c, float height, const char* const (&titles)[Tabs], int first, int selected, int hover,
                      bool animate, menu_hit::Map& hits) {
    ui::banner(c, height);
    std::array<float, Tabs> widths{};
    float width = 0;
    for (size_t i = 0; i < Tabs; ++i) {
        widths[i] = ui::size_of(c.f.strong, 17 * c.s, titles[i]).x + 43 * c.s;
        width += widths[i];
    }
    const float scale = std::min(1.0f, (c.w - 2 * c.safe) / (width + 84 * c.s));
    const float s = c.s * scale;
    width *= scale;
    float x = (c.w - width) * 0.5f;
    const float y = height * 0.5f;
    const float key_width = 25 * s;
    const char* const keys[] = {c.pad ? "L" : "Q", c.pad ? "R" : "E"};
    for (int i = 0; i < 2; ++i) {
        const float kx = i ? x + width + 10 * s : x - 10 * s - key_width;
        const ImVec2 a(kx, y - 11 * s), b(kx + key_width, y + 11 * s);
        c.d->AddRectFilled(a, b, hover == (int)Tabs + i ? ui::kTabInset : ui::kCellDark, 4 * s);
        c.d->AddRect(a, b, ui::kBannerEdge, 4 * s);
        ui::text_mid_centre(c, c.f.strong, 13 * s, kx + key_width * 0.5f, y, ui::kSoft, keys[i]);
        hits.add(kx - 6 * s, 0, kx + key_width + 6 * s, height, i ? menu_hit::kTabNext : menu_hit::kTabPrev, -1);
    }

    static OptionsTabFade fade;
    const ImU32 active_rule = ui::alpha(ui::kGoldHi, fade.update(selected, ImGui::GetTime(), animate));
    for (size_t slot = 0; slot < Tabs; ++slot) {
        const int i = (int)(slot + first) % (int)Tabs;
        const float end = x + widths[i] * scale, middle = (x + end) * 0.5f;
        const bool active = i == selected;
        if (active)
            c.d->AddLine(ImVec2(x + 6 * s, height - 2 * s), ImVec2(end - 6 * s, height - 2 * s), active_rule, std::max(1.0f, 2 * s));
        else if (i == hover)
            c.d->AddRectFilled(ImVec2(x + 2 * s, y - 18 * s), ImVec2(end - 2 * s, y + 18 * s),
                               ui::kCellName, 3 * s);
        const float label_x = middle + 10 * s;
        const ImU32 ink = active ? ui::kInkBright : ui::kSoft;
        const float label_width = ui::size_of(c.f.strong, 17 * s, titles[i]).x;
        options_icon(c, (int)slot, ImVec2(label_x - label_width * 0.5f - 12 * s, y), s, active ? ui::kGoldHi : ui::kAccent);
        c.d->AddText(c.f.strong, 17 * s, ImVec2(label_x - label_width * 0.5f, ui::mid_top(c.f.strong, 17 * s, y)), ink, titles[i]);
        hits.add(x, 0, end, height, menu_hit::kTab, i);
        x = end;
    }
}

} // namespace mkwvk
