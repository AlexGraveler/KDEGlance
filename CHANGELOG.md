# Changelog

## 2.2.0 — 2026-12-29

- Independent audio/video Play/Pause memory; module-size-only middle-double reset.
- Native text selection and copy in PDF and converted office documents.
- Spreadsheet and presentation preview; optional tested Calligra importers.
- Recorded viewer-local navigation keys and a PDF-only scroll tuning prototype.
- Hermetic default-open tests and Debian/Ubuntu packaging based on @sensorium’s #7.
- Accelerated scrolling for converted documents from @guiodic’s #13.

## 2.1.1 — 2026-12-01

### Fixed

- Fixed an issue where files with leading whitespace in their names could display an empty, transparent preview window on KDE Plasma Wayland.

## 2.1.0 — 2026-11-23

- Add automatic KSyntaxHighlighting with theme matching and an optional text setting.
- Remember Markdown source/rendered mode across files and restarts.
- Add a shared background-free filename overlay with persistent placement and larger text.
- Add independent audio repeat and remove the redundant video-repeat settings checkbox.
- Hide video controls after three seconds or on pointer leave; keep controls hidden initially outside.
- Resize video and its window together before continuing zoom inside the screen limit.
- Replace the audio placeholder with an approved darker vector design without bottom shading.
- Keep native one-page settings and fully optional LibreOffice build/test/runtime support.
- Include the complete 2.0.4 lineage: stale KWin-wait renewal and deferred decoder cleanup,
  along with 2.0.3 geometry/fractional-scale fixes and earlier PDF scrolling corrections.

## 2.0.4 — 2026-11-11

- Keep image wheel zoom working after navigation by renewing stale KWin geometry waits.
- Defer media error cleanup to avoid clearing a source inside a decoder callback; ignore stale errors after navigation or closing.
- Add regression coverage for both races.
- Publish the existing Fedora 44 and Fedora 45 RPM builds; the published 2.0.3 Arch/CachyOS package and its build configuration remain unchanged.

## 2.0.3 — 2026-11-10

- Merge Fedora 44 packaging into the common Arch/CachyOS source tree.
- Coordinate image zoom and first image/video geometry with KWin configure.
- Preserve cursor anchors and fractional-scale aspect ratios; handle paused video.
- Retain optional LibreOffice runtime with distribution-neutral error messages.


## 2.0.2 — 2026-10-29

- Fix slow vertical PDF mouse-wheel scrolling: double the speed of 2.0.1
  (54x relative to 2.0.0), in page and text-reflow modes.
- Preserve Ctrl+wheel zoom, horizontal scrolling and all other viewers.

## 2.0.1 — 2026-10-29

- Increase vertical mouse-wheel scrolling twenty-sevenfold in the PDF viewer, including text reflow.
- Preserve Ctrl+wheel zoom, horizontal scrolling and all other viewers, including
  the PDF component embedded in Office previews.

## 2.0.0 — 2026-10-29

This release packages the accepted C++20 / Qt6 / KF6 implementation without
changing its final runtime behavior. See [full release notes](RELEASE-NOTES.md).

- Add text/Markdown, continuous PDF and LibreOffice Writer document previews
  relative to the published Python 1.0.1 feature set.
- Open original local/remote URLs with KDE MIME associations through Enter/keypad
  Enter, closing the preview and stopping its playback first.
- Include independent module geometry/preferences and active-module middle-double
  reset; preserve settings compatibility with the local 1.0.0-5 C++ packages.
- Document accepted photo behavior: ordinary drag pans a zoomed photo, Alt-drag
  moves its window; temporary wheel zoom and manual saved geometry stay separate.
- Include video Repeat, counterclockwise rotation, fullscreen, zoom/pan and shared
  navigation. Repeat is explicitly documented and retained.
- Ship native Dolphin plugins, D-Bus/systemd activation, KWin placement helper,
  updated English documentation, release source archive and tested Arch package.

## Published 1.x history

The GitHub tags `v1.0.0` and `v1.0.1` preserve the previous Python/PyQt6 source and
its original release documentation. Version 1.0.1 was a maintenance/migration and
packaging update. Image/GIF/audio/video preview, rotation, zoom and navigation
already existed in that implementation; they are not claimed as first appearing
in 2.0.0.

Local C++ development checkpoints named 1.0.0-2 through 1.0.0-5 were acceptance
builds, not additional published GitHub releases. Their accepted behavior forms
the stable baseline of 2.0.0.
