# Treeflet 🌿

**A touch-friendly hierarchical notebook, grown from TreeSheets.**

Treeflet is an independent, open-source fork of [TreeSheets](https://github.com/aardappel/treesheets) by Wouter van Oortmerssen. It brings handwritten notes and a more practical touchscreen interface to the original application's unusual nested-grid approach, while preserving its strengths as a lightweight desktop information organizer.

Instead of choosing between a spreadsheet, an outliner and a handwritten notebook, Treeflet aims to let you combine structured text, tables, diagrams, equations and editable ink in the same document. It is designed for students, engineers, researchers and anyone who wants to organize information without being constrained to a conventional page layout.

## What makes Treeflet different?

- **Hierarchical documents:** retain TreeSheets' recursively nested grids, rich text, folding, search and organization tools.
- **Editable drawing cells:** write equations, sketch diagrams and draw graphs with a stylus or mouse. Ink is stored as editable vector strokes alongside a PNG preview inside the document.
- **Inline drawing:** write directly inside selected drawing cells, without opening a separate editor. A dedicated Draw menu and drawing toolbar provide pen, whole-stroke eraser and highlighter controls.
- **Flexible drawing paper:** resize the drawing area without stretching existing handwriting; smooth strokes and higher-resolution previews improve legibility.
- **Touch-friendly display:** independent document magnification from 25% to 300%, pinch zoom where supported, compact toolbars and the option to hide toolbars completely.
- **Linux mobile integration:** manual on-screen keyboard controls and documented Phosh/Stevia configuration.
- **Cross-platform by design:** Linux and macOS development builds share the same document and ink implementation.

## Development status

Treeflet is experimental software, not a finished stable release. Active development takes place on the [`touch-dev` branch](https://github.com/Forenzo/treesheets-touch/tree/touch-dev); the default branch serves as a landing page and retains the upstream code baseline for now.

Basic magnification, drawing input and keyboard suppression have been tested on a Samsung Galaxy Tab Active3 LTE running Nura with Phosh. Linux ARM64 and Apple Silicon compilation have passed for the initial inline drawing implementation. The newer drawing palette and highlighter are awaiting build and device validation. Full cross-platform document round-trip testing remains outstanding.

The application and package may still display the earlier name **TreeSheets Touch** or **TreeSheets** while rebranding is in progress.

## Try a development build

Visit [GitHub Actions](https://github.com/Forenzo/treesheets-touch/actions) and select a successful run on `touch-dev`. Download the appropriate artifact from the run's Artifacts section (GitHub sign-in may be required). Prefer the latest successful run rather than an unfinished build.

| Platform | Development artifact | Status |
| --- | --- | --- |
| Linux ARM64 / Phosh | `treesheets-touch-flatpak-aarch64` | Primary tablet target |
| Debian-compatible ARM64 Linux | Debian package from the baseline workflow | Compilation/package tested |
| Apple Silicon macOS | Disk image from the baseline workflow | Compilation/package tested; device testing pending |

Other desktop platforms are inherited from upstream, but are not currently validated for Treeflet-specific features.

### Linux ARM64 Flatpak

Extract the downloaded ZIP and, from the extracted directory, run:

```sh
flatpak install --system ./TreeSheets-Touch-aarch64.flatpak
flatpak run io.github.Forenzo.TreeSheetsTouch
```

The existing Flatpak ID is intentionally retained to preserve installations during development. It uses the Freedesktop 26.08 runtime; the runtime may need to be installed from Flathub. The stock TreeSheets Flatpak can remain installed alongside it. On Alpine-based systems such as Nura, prefer the Flatpak rather than the Debian package.

For Phosh keyboard setup and troubleshooting, see the [tablet testing guide](https://github.com/Forenzo/treesheets-touch/blob/touch-dev/docs/phosh-testing.md).

### macOS

Download the Apple Silicon disk image from the baseline workflow. The development application may still use the TreeSheets name; keep it separate from any existing installation, and test with copies of documents.

## Document compatibility

Treeflet uses the existing `.cts` container format. Drawing previews are ordinary PNG images with a private, versioned chunk containing vector ink, including paper dimensions and, in newer builds, stroke opacity. The design is intended to let stock TreeSheets display the drawings even when it cannot edit them.

The full save/reopen round trip between Treeflet on Linux, macOS and stock TreeSheets is an explicit testing goal, not yet a compatibility guarantee. Image conversion, resampling or external image editing can remove embedded ink. Use complete cell copies for editable drawings and keep backups of important documents. Older Treeflet builds may display newer drawings without being able to edit them.

See [drawing cell implementation and testing](https://github.com/Forenzo/treesheets-touch/blob/touch-dev/docs/drawing-cells.md).

## Roadmap

- Reliable pen-versus-finger input and palm rejection.
- Touch navigation and more efficient inline drawing updates.
- Free-form annotations and improved drawing tools.
- Cross-platform file compatibility and usability testing.
- Treeflet application identity, artwork and independent releases.

## Build from source

```sh
git clone --branch touch-dev https://github.com/Forenzo/treesheets-touch.git
cd treesheets-touch
cmake -S . -B _build -DCMAKE_BUILD_TYPE=Release
cmake --build _build -j
```

See the [upstream build documentation](https://github.com/aardappel/treesheets#building) for platform dependencies and packaging details. The fork's [GitHub Actions workflows](https://github.com/Forenzo/treesheets-touch/tree/touch-dev/.github/workflows) define the ARM64 Flatpak, Debian and macOS development builds.

## Contributions

Feature requests, bug reports and pull requests are welcome. In particular, feedback from Linux tablet users, stylus users and macOS testers is valuable. Please include your platform, build commit and reproduction steps when reporting bugs. Use the repository's [issue tracker](https://github.com/Forenzo/treesheets-touch/issues).

## Origins and license

Treeflet is a modified version of [TreeSheets](https://strlen.com/treesheets/), originally created by Wouter van Oortmerssen and maintained with contributions from the upstream community. The name combines *tree* and *leaflet*, reflecting its origins and its focus on notebooks and handwritten information.

Treeflet is not the official TreeSheets project. The original authors and contributors deserve credit for the underlying application. The source is distributed under the [Zlib license](ZLIB_LICENSE.txt), with original copyright and license notices retained.

**Ideas take root.**
