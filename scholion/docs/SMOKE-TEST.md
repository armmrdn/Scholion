# Scholion — manual smoke test

A ~5-minute hands-on pass to run **after each refactor step** (alongside `Scholion --selftest`).
The self-test covers the data model + serialization headlessly; this checklist covers the
interaction/rendering layer it can't reach. Nothing here should change during the 1.5 refactor —
if any step behaves differently than before, that's a regression.

> Tip: keep a small 2–3 PDF sample project handy (varied page sizes, some text, ideally one
> password-protected PDF and one you can rename/move to force a relink).

## 0. Launch
- [ ] Bare launch shows the **startup chooser** (logo, title, prompt, four buttons) — all centered.
- [ ] "Add PDF File(s)" / "Add Folder" / "Open Project" each work; "Blank Canvas" opens empty.

- [ ] Open a large existing project → a centred **Loading workspace** panel shows a progress bar and
      the file being rendered; the canvas is still pannable underneath; it fades out once every page
      has appeared. A tiny project opens without the panel flashing.

## 1. Navigate & select
- [ ] Scroll zooms on the cursor; middle-drag and **Space+drag** pan; **Cmd/Ctrl+0** fits all.
- [ ] Zoom past ~2.5× on a text page → the bottom-left status overlay shows **Sharpening (N)** with a
      spinner while detail streams in, and the line disappears once the page is sharp.
- [ ] Click selects a page (dotted border + threads); **Shift+click** selects the whole document;
      **Cmd/Ctrl+click** toggles one page; rubber-band from empty canvas selects; **Cmd/Ctrl+A** all.
- [ ] Drag a selected page (or group of selected pages) — moves rigidly. **Esc** clears selection.
- [ ] Overlap two pages (same document **and** different documents): pressing the visible top page
      drags *that* page, and pressing any page brings it to the front. Reload → stacking order restored.

## 2. Tools (each key toggles; only one active at a time)
- [ ] **P** pen on a page (stays glued through pan/zoom) and on empty canvas (world-locked, in front);
      **Shift** while drawing snaps to a straight 45° line.
- [ ] **H** highlighter Box over text → clean highlight + it appears in **References**; Freehand over a
      figure → translucent marker (no reference).
- [ ] **F** drops a lettered flag; **E** erases strokes/highlights/canvas marks.
- [ ] Lay another page over a flagged page's corner → the flag is hidden where covered (partially
      covered flags are cut cleanly, not shown through).
- [ ] **T** drag creates a text box; a **fixed** box holds size at any zoom; a **Scale** box grows with
      the page. Double-click edits; **Cmd/Ctrl+C/V** duplicates; **Delete** removes.
- [ ] With any tool active, dragging the canvas does **not** move pages/boxes underneath.

## 3. Grouping (the v1.4 feature — exercise it fully)
- [ ] Select pages from **two** documents → **Cmd/Ctrl+G** → colored boundary appears (double line, one
      hue per document); label tab clears the rounded corner.
- [ ] Drag the **frame/label** → whole group moves. Drag a page **inside** the frame → only that page.
- [ ] Drag another page onto the group and **hold ~0.8s** → it flashes and swallows the page (new ring).
- [ ] **Double-click the label** → rename (Enter/click-away/Esc all behave).
- [ ] Right-click a member → **Remove Page from Group** → page flashes its color, boundary snaps in.
- [ ] **Cmd/Ctrl+Shift+G** (or right-click → **Dissolve Group**) dissolves it; pages return to their document.

## 4. Sidebar & references
- [ ] Double-click a page opens the panel; **Viewer** reads pages; **References** lists captured quotes.
- [ ] Disclosure arrow expands the full quote; clicking a reference **zooms to that page**.
- [ ] Attach a note: one click on the placeholder puts the cursor in the field → type → click away;
      the **X** deletes it reliably; re-edit (one click) works.
- [ ] With the panel open, clicking the **already-active** Viewer/References tab closes the panel;
      clicking the other tab switches to it.
- [ ] Notes stay attached to the **correct** quote after adding/removing other highlights.
- [ ] **Export .html** writes a readable file — including when the typed name contains dots or
      symbols or omits the extension (`.html` is appended). Typing `notes` where
      `notes.html` already exists asks before replacing it; **No** writes nothing. Open Documents list: single-click toggles colored
      threads; double-click reveals in folder / relinks a moved PDF.

## 5. Arrange & rotate
- [ ] Right-click a page: **Rotate 90°** (turns in place about its centre; annotations stay aligned;
      undo restores the old position), **Normalize Size** (whole document resizes; each page stays
      centred where it was), Fan V/H, Stack, Return to Stack, **Zoom to Fit Page** (view only — fits
      and centres that page), Copy Page Text.

## 6. Persistence & undo (the critical one for the refactor)
- [ ] **Cmd/Ctrl+S** saves; the corner status shows `Saved <time>` / `Editing…` / a brief `Saved!`.
- [ ] Reload the project → pages, annotations, text boxes (incl. Scale flag), references + notes,
      groups (incl. colors/names), and the viewport all restore intact.
- [ ] Move/copy the whole project folder → PDF links still resolve; move only the `.scholion` → falls
      back; rename a PDF → grey placeholder + **Relink** restores it (grouping survives the relink).
- [ ] **Cmd/Ctrl+Z** repeatedly unwinds everything: annotations, moves, rotate, normalize, text boxes,
      group create/join/remove/ungroup — with no crash and correct state at each step.

## 7. UI & edge cases
- [ ] Settings → **Larger UI** scales all chrome up and persists; light/dark both readable.
- [ ] Text renders real Unicode (ellipsis …, dashes, ·, °) — no "?" boxes.
- [ ] A **password-protected PDF** imports as a labelled indigo placeholder (context menu shows it).
- [ ] Right-click menus, tooltips, and dialogs draw **on top of** text boxes.

---

**Pass criteria:** every box behaves exactly as it did before the change under test. Log anything that
differs — that's the regression the refactor introduced.
