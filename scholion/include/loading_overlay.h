#pragma once
// "Loading workspace" message shown at screen centre while an opened project's pages are still
// being rasterized for the first time. Non-modal and click-through: the canvas stays usable.

void loading_overlay_begin();       // a project finished parsing; its pages are now streaming in
void draw_loading_overlay();        // once per frame, inside the ImGui frame
bool loading_overlay_animating();   // keeps the render loop awake while shown or fading out
void loading_overlay_reset();       // new project / canvas cleared
