#pragma once

#include <array>
#include "vk_menu_hit.h"
#include "vk_ui.h"

namespace mkwvk {

inline void options_mark(ui::Ctx& c, ImVec2 m, float s) {
    // The open right edge and crossing arms form the KAIROS K.
    const auto p = [&](float x, float y) { return m + ImVec2(x * s, y * s); };
    const ImVec2 frame[] = {p(9, -10), p(0, -16), p(-13, -8), p(-13, 8), p(0, 16), p(9, 10)};
    c.d->AddPolyline(frame, 6, ui::kGold, std::max(1.0f, 1.15f * s));
    c.d->AddLine(p(-5, -7), p(-5, 7), ui::kInkBright, 1.8f * s);
    c.d->AddLine(p(-5, 1), p(5, -7), ui::kInkBright, 1.8f * s);
    c.d->AddLine(p(0, -2), p(7, 7), ui::kGoldHi, 1.8f * s);
}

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

struct OptionsTabIndicator {
    ImVec2 start{}, goal{};
    float width = 0, scale = 0;
    double changed = 0, last = -1;

    ImVec2 at(double now) const {
        const float t = std::clamp(float((now - changed) / 0.145), 0.0f, 1.0f);
        return start + (goal - start) * (t * t * (3 - 2 * t));
    }

    ImVec2 update(ImVec2 target, float w, float s, double now, bool animate) {
        if (!animate || last < 0 || now - last > 0.24 || width != w || scale != s) {
            start = goal = target;
            changed = now;
            width = w, scale = s;
        } else if (target.x != goal.x || target.y != goal.y) {
            start = at(now);
            goal = target;
            changed = now;
        }
        last = now;
        return at(now);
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
    const float scale = std::min(1.0f, (c.w - 2 * c.safe - 48 * c.s) / (width + 84 * c.s));
    const float s = c.s * scale;
    width *= scale;
    float x = std::max((c.w - width) * 0.5f, c.safe + 42 * c.s + 41 * s);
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

    const float brand_x = c.safe + 12 * c.s, brand_room = x - 41 * s - brand_x;
    if (brand_room >= 23 * c.s) {
        options_mark(c, ImVec2(brand_x + 13 * c.s, y), 0.82f * c.s);
        if (brand_room >= 111 * c.s)
            ui::spaced(c, c.f.strong, 22 * c.s, ImVec2(brand_x + 69 * c.s, ui::mid_top(c.f.strong, 22 * c.s, y)),
                       ui::kInkBright, "KAIROS", 2.3f * c.s);
    }

    ImVec2 underline{};
    for (size_t slot = 0; slot < Tabs; ++slot) {
        const int i = (int)(slot + first) % (int)Tabs;
        const float end = x + widths[i] * scale, middle = (x + end) * 0.5f;
        const bool active = i == selected;
        if (active || i == hover)
            c.d->AddRectFilled(ImVec2(x + 2 * s, y - 18 * s), ImVec2(end - 2 * s, y + 18 * s),
                               active ? ui::kTabInset : ui::kCellName, 5 * s);
        if (active) underline = ImVec2(middle - 15 * s, middle + 15 * s);
        const float label_x = middle + 10 * s;
        const ImU32 ink = active ? ui::kInkBright : ui::kSoft;
        const float label_width = ui::size_of(c.f.strong, 17 * s, titles[i]).x;
        options_icon(c, (int)slot, ImVec2(label_x - label_width * 0.5f - 12 * s, y), s, active ? ui::kGoldHi : ui::kAccent);
        ui::text_mid(c, c.f.strong, 17 * s, label_x - label_width * 0.5f, y, ink, titles[i]);
        hits.add(x, 0, end, height, menu_hit::kTab, i);
        x = end;
    }
    static OptionsTabIndicator indicator;
    const ImVec2 span = indicator.update(underline, c.w, c.s, ImGui::GetTime(), animate);
    c.d->AddRectFilled(ImVec2(span.x, y + 20 * s), ImVec2(span.y, y + 22 * s), ui::kGoldHi, s);
}

} // namespace mkwvk
