#include "settings.h"
#include "app_state.h"     // g_settings, g_settings_open, g_logo_tex
#include "prefs.h"         // save_prefs, apply_appearance
#include "version.h"       // SCHOLION_VERSION
#include "imgui.h"
#include <algorithm>       // std::max
#include <cstdint>

// ─── Tile button helper ────────────────────────────────────────────────────
//
// Draws a custom-styled clickable tile at the current cursor position.
// If label is null the caller is responsible for drawing the tile's content
// onto the draw list after this call (bg + border are always drawn).
// label_scale scales the font relative to the current ImGui font size.

static bool tile_btn(const char* id, float w, float h,
                     ImU32 bg, ImU32 border, float border_w,
                     const char* label, ImU32 label_col,
                     float label_scale = 1.0f)
{
    ImVec2 p  = ImGui::GetCursorScreenPos();
    bool   ok = ImGui::InvisibleButton(id, {w, h});

    ImU32 draw_border = border;
    if (ImGui::IsItemHovered() && border_w < 2.0f)
        draw_border = IM_COL32(91, 141, 238, 140);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p, {p.x + w, p.y + h}, bg, 6.0f);
    dl->AddRect      (p, {p.x + w, p.y + h}, draw_border, 6.0f, 0, border_w);

    if (label && label[0]) {
        ImFont* font   = ImGui::GetFont();
        float   fs     = ImGui::GetFontSize() * label_scale;
        ImVec2  ts     = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, label);
        ImVec2  tp     = {p.x + (w - ts.x) * 0.5f,
                          p.y + (h - ts.y) * 0.5f};
        dl->AddText(font, fs, tp, label_col, label);
    }
    return ok;
}

// ─── Settings popup ─────────────────────────────────────────────────────────

void draw_settings_popup() {
    if (!g_settings_open) return;

    ImVec2 vp = ImGui::GetMainViewport()->Size;
    ImGui::SetNextWindowPos({vp.x * 0.5f, vp.y * 0.5f}, ImGuiCond_Appearing, {0.5f, 0.5f});
    ImGui::SetNextWindowSizeConstraints({360.0f, 100.0f}, {520.0f, vp.y * 0.9f});

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse
                           | ImGuiWindowFlags_NoSavedSettings
                           | ImGuiWindowFlags_AlwaysAutoResize;

    if (!ImGui::Begin("Settings", &g_settings_open, flags)) {
        ImGui::End();
        return;
    }

    if (ImGui::IsKeyPressed(ImGuiKey_Escape) || ImGui::IsKeyPressed(ImGuiKey_Enter)) {
        g_settings_open = false;
        ImGui::End();
        return;
    }

    // ── Appearance ────────────────────────────────────────────────────────
    ImGui::SeparatorText("Appearance");
    {
        const ImU32 SEL   = IM_COL32(91, 141, 238, 255);
        const ImU32 UNSEL = IM_COL32(50, 58, 76, 200);
        const float GAP   = 6.0f;
        const float H     = 52.0f;
        float avail = ImGui::GetContentRegionAvail().x;
        float W     = (avail - 2.0f * GAP) / 3.0f;

        // Dark
        bool dark = g_settings.dark_mode;
        if (tile_btn("##th_dark", W, H,
                     IM_COL32(31, 31, 33, 255),
                     dark ? SEL : UNSEL, dark ? 2.0f : 1.0f,
                     "Dark", IM_COL32(225, 228, 237, 255))) {
            if (!g_settings.dark_mode) { g_settings.dark_mode = true; apply_appearance(); save_prefs(); }
        }
        ImGui::SameLine(0, GAP);

        // Light
        bool light = !g_settings.dark_mode;
        if (tile_btn("##th_light", W, H,
                     IM_COL32(235, 232, 227, 255),
                     light ? SEL : UNSEL, light ? 2.0f : 1.0f,
                     "Light", IM_COL32(30, 30, 35, 255))) {
            if (g_settings.dark_mode) { g_settings.dark_mode = false; apply_appearance(); save_prefs(); }
        }
        ImGui::SameLine(0, GAP);

        // Larger UI — toggle, neutral bg, label drawn at 1.4× scale as a preview
        bool lu = g_settings.large_ui;
        ImU32 lu_bg = ImGui::GetColorU32(ImGuiCol_FrameBg);
        if (tile_btn("##th_large", W, H,
                     lu_bg,
                     lu ? SEL : UNSEL, lu ? 2.0f : 1.0f,
                     "Aa", ImGui::GetColorU32(ImGuiCol_Text), 1.4f)) {
            g_settings.large_ui = !g_settings.large_ui;
            apply_appearance();
            save_prefs();
        }
    }

    ImGui::Spacing();
    bool prev_vignette = g_settings.vignette_on;
    ImGui::Checkbox("Canvas Vignette", &g_settings.vignette_on);
    if (g_settings.vignette_on != prev_vignette)
        save_prefs();

    // ── Canvas Grid ───────────────────────────────────────────────────────
    ImGui::Spacing();
    ImGui::SeparatorText("Canvas Grid");
    {
        const ImU32 SEL   = IM_COL32(91, 141, 238, 255);
        const ImU32 UNSEL = IM_COL32(50, 58, 76, 200);
        const float GAP   = 6.0f;
        const float H     = 64.0f;
        float avail = ImGui::GetContentRegionAvail().x;
        float W     = (avail - 2.0f * GAP) / 3.0f;

        // Preview colors track the selected dark/light theme, NOT the popup's own theme.
        bool  pv_dark  = g_settings.dark_mode;
        ImU32 canvas_bg   = pv_dark ? IM_COL32(31, 31, 33, 255)    : IM_COL32(235, 232, 227, 255);
        ImU32 pattern_col = pv_dark ? IM_COL32(255, 255, 255, 48)   : IM_COL32(0, 0, 0, 50);
        ImU32 label_col   = pv_dark ? IM_COL32(255, 255, 255, 190)  : IM_COL32(10, 10, 15, 190);

        GridMode prev_grid = g_settings.grid_mode;
        ImFont*  font      = ImGui::GetFont();
        float    fs        = ImGui::GetFontSize();

        // ── Off ──
        {
            bool sel = g_settings.grid_mode == GridMode::Off;
            if (tile_btn("##gd_off", W, H,
                         canvas_bg, sel ? SEL : UNSEL, sel ? 2.0f : 1.0f,
                         "Off", label_col))
                g_settings.grid_mode = GridMode::Off;
        }
        ImGui::SameLine(0, GAP);

        // ── Grid (Lines) ── — pattern drawn after the tile call
        {
            bool   sel = g_settings.grid_mode == GridMode::Lines;
            ImVec2 p   = ImGui::GetCursorScreenPos();

            if (tile_btn("##gd_lines", W, H,
                         canvas_bg, sel ? SEL : UNSEL, sel ? 2.0f : 1.0f,
                         nullptr, 0))
                g_settings.grid_mode = GridMode::Lines;

            ImDrawList* dl = ImGui::GetWindowDrawList();
            dl->PushClipRect({p.x + 2.0f, p.y + 2.0f},
                             {p.x + W  - 2.0f, p.y + H - 2.0f}, true);
            const float step = 10.0f;
            for (float x = p.x + step; x < p.x + W;  x += step)
                dl->AddLine({x, p.y}, {x, p.y + H}, pattern_col, 1.0f);
            for (float y = p.y + step; y < p.y + H; y += step)
                dl->AddLine({p.x, y}, {p.x + W, y}, pattern_col, 1.0f);
            dl->PopClipRect();

            const char* lbl = "Grid";
            ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, lbl);
            dl->AddText(font, fs,
                        {p.x + (W - ts.x) * 0.5f, p.y + (H - ts.y) * 0.5f},
                        label_col, lbl);
        }
        ImGui::SameLine(0, GAP);

        // ── Dots ── — pattern drawn after the tile call
        {
            bool   sel = g_settings.grid_mode == GridMode::Dots;
            ImVec2 p   = ImGui::GetCursorScreenPos();

            if (tile_btn("##gd_dots", W, H,
                         canvas_bg, sel ? SEL : UNSEL, sel ? 2.0f : 1.0f,
                         nullptr, 0))
                g_settings.grid_mode = GridMode::Dots;

            ImDrawList* dl = ImGui::GetWindowDrawList();
            dl->PushClipRect({p.x + 2.0f, p.y + 2.0f},
                             {p.x + W  - 2.0f, p.y + H - 2.0f}, true);
            const float step = 10.0f;
            for (float x = p.x + step; x < p.x + W;  x += step)
                for (float y = p.y + step; y < p.y + H; y += step)
                    dl->AddCircleFilled({x, y}, 1.5f, pattern_col);
            dl->PopClipRect();

            const char* lbl = "Dots";
            ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, lbl);
            dl->AddText(font, fs,
                        {p.x + (W - ts.x) * 0.5f, p.y + (H - ts.y) * 0.5f},
                        label_col, lbl);
        }

        if (g_settings.grid_mode != prev_grid)
            save_prefs();
    }

    // ── Performance ───────────────────────────────────────────────────────
    ImGui::Spacing();
    ImGui::SeparatorText("Performance");
    bool prev_compat = g_settings.compat_mode;
    ImGui::Checkbox("Compatibility Mode", &g_settings.compat_mode);
    ImGui::PushTextWrapPos(ImGui::GetCursorPos().x + 340.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("Caps PDF rendering at Low quality when zoomed out, "
                       "freezes re-rendering at extreme zoom levels, and limits "
                       "the frame rate to 30 fps. Saves globally across all projects.");
    ImGui::PopStyleColor();
    ImGui::PopTextWrapPos();
    if (g_settings.compat_mode != prev_compat)
        save_prefs();

    // ── Keyboard Shortcuts ────────────────────────────────────────────────
    ImGui::Spacing();
    ImGui::SeparatorText("Keyboard Shortcuts");
    if (ImGui::BeginTable("##keys", 2, ImGuiTableFlags_BordersInnerV
                                     | ImGuiTableFlags_RowBg
                                     | ImGuiTableFlags_SizingStretchSame)) {
        ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthStretch, 0.55f);
        ImGui::TableSetupColumn("Key",    ImGuiTableColumnFlags_WidthStretch, 0.45f);
        ImGui::TableHeadersRow();

#ifdef __APPLE__
#define MODK "Cmd"
#else
#define MODK "Ctrl"
#endif
        auto row = [](const char* action, const char* key) {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0); ImGui::TextUnformatted(action);
            ImGui::TableSetColumnIndex(1); ImGui::TextDisabled("%s", key);
        };

        row("Pan",                             "Middle-drag / Space+drag");
        row("Zoom",                            "Scroll wheel");
        row("Zoom to Fit",                     MODK "+0 / Middle double-click");
        row("Toggle Status Overlay",           "F3");
        row("Full-Text Search",                MODK "+F");
        row("Select Page",                     "Click");
        row("Open Sidebar Viewer",             "Double-click");
        row("Toggle Sidebar Viewer",           "Space (tap)");
        row("Move Page",                       "Drag");
        row("Toggle Whole-Document Selection", "Shift+click");
        row("Toggle Item in Selection",        MODK "+click");
        row("Select All",                      MODK "+A");
        row("Rubber-Band Select",              "Drag empty canvas");
        row("Clear Selection / Close Sidebar Viewer", "Escape");
        row("Text Tool",                       "T");
        row("Pen Tool",                        "P");
        row("Highlight Tool",                  "H");
        row("Create Text Box",                 "Drag (T active)");
        row("Edit Text Box",                   "Double-click box");
        row("Duplicate Text Box",              MODK "+C, " MODK "+V");
        row("Delete Text Box",                 "Delete / Backspace");
        row("Undo",                            MODK "+Z");
        row("Save",                            MODK "+S");
        ImGui::EndTable();
#undef MODK
    }

    // ── Footer ─────────────────────────────────────────────────────────────
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));

    auto center_line = [](const char* s) {
        float avail = ImGui::GetContentRegionAvail().x;
        float tw    = ImGui::CalcTextSize(s).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, (avail - tw) * 0.5f));
        ImGui::TextUnformatted(s);
    };

    if (g_logo_tex) {
        const float logo = 44.0f;
        float avail = ImGui::GetContentRegionAvail().x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, (avail - logo) * 0.5f));
        ImGui::Image(static_cast<ImTextureID>(static_cast<uintptr_t>(g_logo_tex)), {logo, logo});
        ImGui::Spacing();
    }

    center_line("Scholion is a canvas-style PDF review utility.");
    center_line("designed and built by @armmrdn (2026)");
    ImGui::Spacing();
    center_line("a scholion is any note, detail, or definition");
    center_line("handwritten into the margin of a manuscript");
    center_line("by its previous scholars and readers");

    ImGui::Spacing();
    {
        const char* ver = "v" SCHOLION_VERSION;
        float ver_w = ImGui::CalcTextSize(ver).x;
        float avail  = ImGui::GetContentRegionAvail().x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, avail - ver_w));
        ImGui::TextDisabled("%s", ver);
    }

    ImGui::PopStyleColor();
    ImGui::End();
}
