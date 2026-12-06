#pragma once

#include <array>
#include "vk_menu_hit.h"
#include "vk_ui.h"

namespace mkwvk {

template <size_t Tabs>
void draw_options_bar(ui::Ctx& c, float height, const char* const (&titles)[Tabs], int first, int selected, int hover,
                      const char* brand, menu_hit::Map& hits) {
    ui::banner(c, height);
    std::array<float, Tabs> widths{};
    float width = 0;
    for (size_t i = 0; i < Tabs; ++i) {
        widths[i] = ui::size_of(c.f.strong, 19.0f * c.s, titles[i]).x + 36 * c.s;
        width += widths[i];
    }
    const float scale = std::min(1.0f, c.w / (width + 105 * c.s));
    const float s = c.s * scale;
    width *= scale;
    float x = (c.w - width) * 0.5f;
    const float y = height * 0.5f;
    const float key_width = 26 * s;
    const char* const keys[] = {c.pad ? "L" : "Q", c.pad ? "R" : "E"};
    for (int i = 0; i < 2; ++i) {
        const float kx = i ? x + width + 14 * s : x - 14 * s - key_width;
        const ImVec2 a(kx, y - 11 * s), b(kx + key_width, y + 11 * s);
        c.d->AddRectFilled(a, b, hover == (int)Tabs + i ? ui::kTabInset : ui::kCellDark, 3 * s);
        c.d->AddRect(a, b, ui::kBannerEdge, 3 * s);
        ui::text_mid_centre(c, c.f.strong, 13 * s, kx + key_width * 0.5f, y, ui::kInk, keys[i]);
        hits.add(kx - 6 * s, 0, kx + key_width + 6 * s, height, i ? menu_hit::kTabNext : menu_hit::kTabPrev, -1);
    }

    const float brand_room = x - 53 * s - c.safe;
    if (ui::size_of(c.f.strong, 17 * s, brand).x <= brand_room)
        ui::text_mid(c, c.f.strong, 17 * s, c.safe + 6 * s, y, ui::kInkBright, brand);

    for (size_t slot = 0; slot < Tabs; ++slot) {
        const int i = (int)(slot + first) % (int)Tabs;
        const float end = x + widths[i] * scale;
        const bool active = i == selected;
        if (active || i == hover)
            c.d->AddRectFilled(ImVec2(x + 2 * s, y - 17 * s), ImVec2(end - 2 * s, y + 17 * s), ui::kTabInset, 5 * s);
        if (active)
            c.d->AddRectFilled(ImVec2(x + 9 * s, height - 3 * s), ImVec2(end - 9 * s, height), ui::kAccent);
        ui::text_mid_centre(c, c.f.strong, 19 * s, (x + end) * 0.5f, y, active ? ui::kInkBright : ui::kSoft, titles[i]);
        hits.add(x, 0, end, height, menu_hit::kTab, i);
        x = end;
    }
}

} // namespace mkwvk
