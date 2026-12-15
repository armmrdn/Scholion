#pragma once

class Canvas;

/// Small always-visible status overlay pinned to the bottom-left corner.
/// Shows a colored FPS health dot, page count, the current zoom %, and — only while close-zoom
/// detail is still streaming in — a "Sharpening" line with a spinner. Toggled with F3.
class PerformanceOverlay {
public:
    // Feed per-frame timing; maintains a rolling FPS average. `active` is false
    // when the app is running event-driven idle frames (long inter-frame gaps):
    // those deltas are not representative of render performance, so they are not
    // sampled — the FPS reading freezes at its last interactive value and the
    // overlay shows an "idle" state instead of a misleading low number.
    void update(float delta_time, bool active);

    // Emit the ImGui window. Must be called inside an ImGui frame, before
    // ImGui::Render(). Reads zoom % from the canvas.
    void draw(const Canvas& canvas);

    void toggle()        { m_visible = !m_visible; }
    bool visible() const { return m_visible; }

    // Page count tracking; defaults to 0/0.
    void set_page_count(int shown, int total) { m_pages_shown = shown; m_pages_total = total; }

    // High-detail tiles still pending (see rast_pending_tiles); 0 hides the Sharpening line.
    void set_pending_tiles(int n) { m_pending_tiles = n; }

    float fps() const { return m_fps; }

private:
    static constexpr int FPS_HISTORY = 90;
    float m_fps_history[FPS_HISTORY] = {};
    int   m_fps_head  = 0;
    int   m_fps_count = 0;
    float m_fps       = 0.0f;
    bool  m_idle      = false;  // true when running event-driven idle frames

    int   m_pages_shown = 0;
    int   m_pages_total = 0;
    int   m_pending_tiles = 0;

    bool  m_visible = true;  // visible by default for now; F3 toggles
};
