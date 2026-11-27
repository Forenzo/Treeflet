# Drawing cell prototype

Select one cell, then choose View > Edit drawing cell. The modal editor offers fixed-width strokes, pen colors, a whole-stroke eraser, local undo and Clear. OK embeds the result in the selected cell; Cancel leaves the document unchanged. Existing ordinary images are not overwritten.

The preview is an ordinary 800 x 500 PNG. A private ancillary PNG chunk (tsIK) stores versioned vector data, with CRC, bounded counts and coordinate validation. Existing CTS image storage keeps the raw bytes, so no document version change is needed. Stock TreeSheets can display the preview; only Touch can edit its strokes. Image conversion, pixel resampling or external editors may strip the chunk, leaving a non-editable preview. Keep original documents and avoid those operations on drawing cells. Cross-platform round-trip and stock compatibility must be tested, not assumed.

Initial editor accepts pointer events; actual Wacom delivery on Wayland, palm rejection, inline drawing, pressure and highlighter are not implemented/verified yet. Document undo works per accepted editor session; local Undo acts per drawing operation. Drawing toolbar currently reuses the image icon. The initial model uses a fixed logical canvas.

Run standalone codec tests: `c++ -std=c++20 tests/touchink_test.cpp -o /tmp/touchink-test && /tmp/touchink-test`.
