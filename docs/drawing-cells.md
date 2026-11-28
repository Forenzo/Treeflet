# Drawing cell prototype

Select one cell, then choose Draw > Edit drawing cell. The modal editor offers fixed-width strokes, pen colors, a whole-stroke eraser, local undo and Clear. OK embeds the result in the selected cell; Cancel leaves the document unchanged. Existing ordinary images are not overwritten.

The preview is an ordinary PNG rendered at twice the logical paper dimensions (default 1600 x 1000). A private ancillary PNG chunk (tsIK) stores versioned vector data, with CRC, bounded counts and coordinate validation. Existing CTS image storage keeps the raw bytes, so no document version change is needed. Stock TreeSheets can display the preview; only Touch can edit its strokes. Touch blocks JPEG conversion and pixel resampling for a selection containing ink, including unrecognized ink payload versions; use display-only scaling instead. Stock TreeSheets and external editors can still strip the chunk. Clipboard bitmap copies contain only the preview; copying the entire cell is the intended editable-copy operation. Keep original documents. Cross-platform round-trip and stock compatibility must be tested, not assumed.

Initial editor accepts pointer events; actual Wacom delivery on Wayland, palm rejection, inline drawing, pressure and highlighter are not implemented/verified yet. Document undo works per accepted editor session; local Undo acts per drawing operation. A dedicated pen toolbar icon and Draw menu are available. Double-click an already selected drawing cell to reopen it without navigating the menu.

Run standalone codec tests: `c++ -std=c++20 tests/touchink_test.cpp -o /tmp/touchink-test && /tmp/touchink-test`.

## Round-trip acceptance test

1. On Linux Touch, create a new disposable CTS sheet with a drawing and text in adjacent cells. Draw two differently colored strokes, erase one, undo, accept, then save. Close and reopen, reopen the editor and modify a stroke. Save again.
2. On macOS Touch, open a copy of that CTS file, check both preview and editable strokes, add a stroke and save under another name. Reopen that copy on Linux Touch and verify strokes are still editable.
3. Open a copy in stock TreeSheets; verify the preview, save without resampling/converting, then reopen that copy in Touch and verify editability. Do not use an important notebook for this test.
4. In Touch, copy the entire drawing cell, move it, undo/redo, use display-only scaling, and verify that JPEG conversion and pixel resampling are blocked. Confirm that normal images can still be converted and resized.
5. Repeat with S Pen on Phosh and mouse on macOS. Log versions, build commit and screenshots or observations. These are acceptance criteria, not completed tests.

## Resizable paper

Use Paper size in the drawing editor to set width and height in logical units (100–1600 each, total area at most 1,600,000). Existing coordinates and stroke widths remain unchanged; increasing the dimensions adds room to the right/bottom, and shrinking is rejected if it would cut off recorded points. Undo restores the previous paper dimensions. The original fixed 800 x 500 size still uses ink payload version 1; other sizes use version 2 with explicit dimensions. Current builds read both; older drawing-enabled builds can show the PNG but cannot edit version 2. Stock CTS container format is unchanged. Test resize/undo/reopen on both platforms before using on important notebooks.
