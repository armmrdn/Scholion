#include "loading_overlay.h"
#include "app_state.h"   // g_documents, g_settings
#include "imgui.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <string>
#include <unordered_set>

namespace {

enum class Phase { Hidden, Loading, FadingOut };

Phase  s_phase      = Phase::Hidden;
double s_begin_time = 0.0;   // ImGui time of the first frame after loading_overlay_begin()
double s_fade_start = 0.0;
bool   s_need_begin_time = false;
// Pages that have shown a texture at least once since loading began. Counting "has a texture
// right now" instead could stall the overlay forever: zooming in mid-load replaces a page's
// queued Thumb with a Low render, and if that page is then panned off-screen under VRAM pressure
// its Low texture is evicted, leaving it with no texture until it is seen again. Remembering
// also keeps the progress bar from ever moving backwards.
std::unordered_set<uint64_t> s_loaded_ids;

// Small projects finish before the user can read anything; only show the message if loading
// is still going after this long, so it never flashes.
constexpr double SHOW_DELAY = 0.25;
constexpr double FADE_TIME  = 0.35;

struct Progress { int done = 0, total = 0; std::string current; };

// A page counts as loaded once it has had any texture (see s_loaded_ids). Pages that can never
// render (missing PDF, password-protected, or a failed rasterization) count as done so they can't
// stall the overlay.
Progress measure() {
    Progress p;
    for (const auto& doc : g_documents) {
        if (doc.missing || doc.locked) continue;
        for (const auto& pg : doc.pages) {
            ++p.total;
            if (pg.rast_failed || pg.tex_thumb || pg.tex_low || pg.tex_high)
                s_loaded_ids.insert(pg.id);
            if (s_loaded_ids.count(pg.id)) ++p.done;
            else if (p.current.empty())
                p.current = std::filesystem::path(doc.path).filename().string();
        }
    }
    return p;
}

} // namespace

void loading_overlay_begin() {
    s_phase           = Phase::Loading;
    s_need_begin_time = true;   // stamped on the next drawn frame (this can run headless)
    s_loaded_ids.clear();
}

void loading_overlay_reset() {
    s_phase = Phase::Hidden;
    s_need_begin_time = false;
    s_loaded_ids.clear();
}

bool loading_overlay_animating() { return s_phase != Phase::Hidden; }

void draw_loading_overlay() {
    if (s_phase == Phase::Hidden) return;

    double now = ImGui::GetTime();
    if (s_need_begin_time) { s_begin_time = now; s_need_begin_time = false; }

    Progress prog = measure();
    if (s_phase == Phase::Loading && prog.done >= prog.total) {
        if (now - s_begin_time < SHOW_DELAY) { s_phase = Phase::Hidden; return; }  // never shown
        s_phase      = Phase::FadingOut;
        s_fade_start = now;
    }

    float alpha = 1.0f;
    if (s_phase == Phase::Loading) {
        if (now - s_begin_time < SHOW_DELAY) return;
        alpha = (float)std::min(1.0, (now - s_begin_time - SHOW_DELAY) / FADE_TIME);   // fade in
    } else {
        double t = (now - s_fade_start) / FADE_TIME;
        if (t >= 1.0) { s_phase = Phase::Hidden; return; }
        alpha = 1.0f - (float)t;
    }

    const bool dark = g_settings.dark_mode;
    const ImU32 bg     = dark ? IM_COL32( 24,  25,  30, 225) : IM_COL32(246, 244, 240, 235);
    const ImU32 title  = dark ? IM_COL32(230, 232, 240, 255) : IM_COL32( 30,  32,  40, 255);
    const ImU32 sub    = dark ? IM_COL32(140, 145, 160, 255) : IM_COL32(105, 108, 120, 255);
    const ImU32 track  = dark ? IM_COL32( 60,  64,  78, 255) : IM_COL32(210, 207, 200, 255);
    const ImU32 fill   = IM_COL32(91, 141, 238, 255);

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float fs  = ImGui::GetFontSize();
    const float W   = std::max(300.0f, fs * 20.0f);
    const float PAD = fs * 1.1f;
    const float BAR = std::max(3.0f, fs * 0.2f);
    const float H   = PAD * 2.0f + fs * 2.6f + BAR;
    ImVec2 tl = {vp->WorkPos.x + (vp->WorkSize.x - W) * 0.5f,
                 vp->WorkPos.y + (vp->WorkSize.y - H) * 0.5f};

    auto with_alpha = [alpha](ImU32 c) {
        ImU32 a = (ImU32)(((c >> IM_COL32_A_SHIFT) & 0xFF) * alpha);
        return (c & ~IM_COL32_A_MASK) | (a << IM_COL32_A_SHIFT);
    };

    // Background list: above the canvas (and its flags/text boxes, provided this is drawn after
    // them) but below every ImGui window, so menus and dialogs stay on top. It is not a window,
    // so it never takes mouse input — the workspace stays usable while pages stream in.
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    dl->AddRectFilled(tl, {tl.x + W, tl.y + H}, with_alpha(bg), fs * 0.6f);

    const char* head = "Loading workspace";
    ImVec2 hs = ImGui::CalcTextSize(head);
    float y = tl.y + PAD;
    dl->AddText({tl.x + (W - hs.x) * 0.5f, y}, with_alpha(title), head);
    y += fs * 1.5f;

    // Determinate bar with a soft highlight sweeping across the filled part, so a long single
    // page (a huge scan) still reads as "working" rather than frozen.
    float bx0 = tl.x + PAD, bx1 = tl.x + W - PAD;
    float frac = prog.total > 0 ? (float)prog.done / (float)prog.total : 1.0f;
    float fx   = bx0 + (bx1 - bx0) * frac;
    dl->AddRectFilled({bx0, y}, {bx1, y + BAR}, with_alpha(track), BAR * 0.5f);
    if (fx > bx0) {
        dl->AddRectFilled({bx0, y}, {fx, y + BAR}, with_alpha(fill), BAR * 0.5f);
        float sweep = (float)std::fmod(now * 0.8, 1.0);
        float sx    = bx0 + (fx - bx0) * sweep;
        float sw    = std::min(fs * 3.0f, fx - bx0);
        dl->PushClipRect({bx0, y}, {fx, y + BAR}, true);
        dl->AddRectFilledMultiColor({sx - sw, y}, {sx, y + BAR},
                                    with_alpha(IM_COL32(255, 255, 255, 0)),
                                    with_alpha(IM_COL32(255, 255, 255, 90)),
                                    with_alpha(IM_COL32(255, 255, 255, 90)),
                                    with_alpha(IM_COL32(255, 255, 255, 0)));
        dl->PopClipRect();
    }
    y += BAR + fs * 0.6f;

    std::string line = prog.current.empty()
        ? std::to_string(prog.done) + " / " + std::to_string(prog.total) + " pages"
        : prog.current + "  \xc2\xb7  " + std::to_string(prog.done) + " / " +
          std::to_string(prog.total) + " pages";
    // Long filenames are clipped to the panel rather than overflowing it.
    ImVec2 ls = ImGui::CalcTextSize(line.c_str());
    float lx = std::max(bx0, tl.x + (W - ls.x) * 0.5f);
    dl->PushClipRect({bx0, y}, {bx1, y + fs * 1.2f}, true);
    dl->AddText({lx, y}, with_alpha(sub), line.c_str());
    dl->PopClipRect();
}
