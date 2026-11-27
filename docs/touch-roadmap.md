# TreeSheets Touch — development roadmap

TreeSheets Touch is a touch- and stylus-oriented fork of TreeSheets. The aim is a lightweight, offline notebook for tablets, while retaining the existing nested-cell model and desktop behavior.

Upstream: https://github.com/aardappel/treesheets
Development branch: `touch-dev`; keep `master` as a clean upstream baseline.
Initial upstream tree: `8691c53589e67f2278786e2baec6b43c50cbd096` (tree SHA, not commit SHA).

## Targets and priorities

- Linux ARM64, including Alpine/musl and Phosh; Galaxy Tab Active3 SM-T575 is the first physical test device.
- Native Apple Silicon macOS; retain conventional keyboard and mouse interaction.
- Independent viewport magnification (target 25–300%), manual keyboard control, editable drawing cells and embedded ink are essential.
- Free-form annotations over existing cells are a subsequent milestone. Pressure sensitivity is optional.

## Source audit and implementation order

### 0. Reproduce an unmodified build

Upstream CMake requires C++20 and wxWidgets 3.3.4 (downloaded if unavailable). Its existing CI builds Linux aarch64 Debian packages/AppImages and universal macOS disk images. Neither a Debian binary nor a glibc AppImage establishes native musl compatibility. Build and test separately against the actual tablet environment. Record OS, architecture, libc, compiler, wx backend and build revision; do not replace the currently working installation.

### 1. Viewport magnification

- `src/document.h`: `UpdateLayout`, `UpdateViewport`, `Draw`, `UpdateHover`, scrolling/anchor helpers. Existing `scaledviewingmode` clamps fit scale to 1–5 and assumes enlargement does not require scrolling; changing that clamp alone is insufficient.
- `src/tscanvas.h`: `OnZoomGesture` currently maps pinch to hierarchy traversal. Keep existing hierarchy commands and add independent magnification, including a reset and visible percentage.
- `src/tsframe.h`: add distinct View menu/toolbar controls; avoid conflicting shortcuts. Default desktop behavior remains unchanged unless new mode is selected.
- Define a single device/document-coordinate transform for painting, hit testing, scroll extents, invalidation, selection and pinch anchoring. Audit GTK scrollbar workaround, drag auto-scroll, caret, rendering/printing/export paths.
- Zoom changes view state only, never font sizes or document contents. Start with per-open-document state; decide persistence separately after format audit.

Acceptance: 25/50/75/100/150/300% on a large nested grid; select cells and drag accurately at all scales; scroll to all edges; verify resize and pinch; no document modification or changed print/export size.

### 2. Manual virtual keyboard

- `src/tscanvas.h`: `OnLeftDown` explicitly focuses filter then canvas on non-Windows; `OnRightDown` also takes focus. Audit these alongside character/IME events and menu commands.
- Distinguish navigation, text editing and pen mode. Selecting cells or drawing should not summon the keyboard; explicit text edit or keyboard control should.
- First identify Phosh OSK and compositor protocol on the real device. Use app-local input handling where supported, not a global OSK disable. Preserve Unicode, hardware keyboards, IME and accessibility.

Acceptance: tap cells repeatedly with OSK hidden; summon and dismiss on demand; type and edit with soft and physical keyboards; switch to pen without OSK popping up.

### 3. Drawing cells

- Model a drawing as canvas dimensions plus ordered strokes in cell-local logical coordinates; each stroke contains points, color, width and tool (pen/highlighter). Fixed width suffices for v1.
- Prototype in a dedicated drawing cell using the existing canvas; route input before normal selection handlers while drawing; commit one undo operation per stroke.
- `src/cell.h`: integrate content, layout, rendering, cloning and Save/LoadWhich. Audit copy/paste, moving cells, delete, undo/redo, image/export/print and data limits.
- `src/document.h` SaveDB and `src/system.h` LoadDB: audit versioned CTS format and encrypted/autosave paths before choosing storage. Store vector ink in the document, not sidecar files. Preserve old CTS reading; if a format revision is necessary, reject incompatible versions clearly rather than silently losing ink.
- Do not promise stock TreeSheets can open new ink-bearing documents. Validate round trips between our Linux and macOS builds; optional flattened image export for sharing.

Acceptance: write with stylus or mouse; undo, erase, change color/width, save, close and reopen; move/copy a drawing cell; ink remains editable on the other platform. Verify normal documents and old files still work.

### 4. Free-form annotations

Add ink anchored to cells or defined document regions with clear layering and predictable behavior on resize/move/fold. Add highlighter, palm rejection where hardware/backend permits, and optional pressure support. Do not require pressure for basic ink.

## Release policy

No replacement of the working tablet app until a baseline build and manual smoke test pass. Keep original licensing and attribution; use separate test copies of documents. New format changes need explicit compatibility and recovery tests. No automatic publishing of experimental builds.

Feature requests and issue reports are welcome.
