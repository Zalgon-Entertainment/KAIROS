#pragma once

#include "vk_progress.h"
#include "vk_ui.h"

namespace mkwvk {

inline void draw_startup_art(ui::Ctx& c, const StartupView& view, ImTextureData* artwork, float aspect) {
    constexpr ImU32 background = ui::rgba(0, 0, 0), ink = ui::rgba(246, 247, 250),
                    secondary = ui::rgba(166, 173, 189), track = ui::rgba(38, 42, 51), fill = ui::rgba(196, 209, 250);
    const float s = std::min({c.s, c.w / 580, c.h / 660});
    const float cx = c.w * 0.5f;
    c.d->AddRectFilled(ImVec2(0, 0), ImVec2(c.w, c.h), background);

    const float image_h = std::min(456 * s, (c.w - 48 * s) / aspect);
    const float body_h = view.title.empty() ? 0 : 112 * s;
    const float top = (c.h - image_h - body_h) * 0.5f;
    if (artwork) {
        const float half_w = image_h * aspect * 0.5f;
        c.d->AddImage(artwork->GetTexRef(), ImVec2(cx - half_w, top), ImVec2(cx + half_w, top + image_h));
    } else {
        ui::text_mid_centre(c, c.f.strong, 38 * s, cx, top + image_h * 0.5f, ink, "ZALGON ENTERTAINMENT");
    }
    if (view.title.empty()) return;

    const float x0 = cx - 250 * s, x1 = cx + 250 * s, y = top + image_h + 18 * s;
    ui::text(c, c.f.strong, 25 * s, ImVec2(x0, y), ink, view.title.c_str());
    if (!view.pct.empty())
        ui::text_mid_right(c, c.f.strong, 19 * s, x1, y + 13 * s, ink, view.pct.c_str());

    const float bar = y + 41 * s;
    const float thickness = std::max(2.0f, 4 * s);
    c.d->AddRectFilled(ImVec2(x0, bar), ImVec2(x1, bar + thickness), track);
    if (view.fraction > 0) {
        const float end = x0 + (x1 - x0) * (float)std::min(view.fraction, 1.0);
        c.d->AddRectFilled(ImVec2(x0, bar), ImVec2(end, bar + thickness), fill);
    }
    ui::text_mid(c, c.f.body, 15 * s, x0, y + 61 * s, secondary, view.left.c_str());
    if (!view.right.empty())
        ui::text_mid_right(c, c.f.body, 15 * s, x1, y + 61 * s, secondary, view.right.c_str());
    if (!view.hint.empty())
        ui::text(c, c.f.body, 13 * s, ImVec2(x0, y + 77 * s), secondary, view.hint.c_str(), x1 - x0);
}

} // namespace mkwvk
