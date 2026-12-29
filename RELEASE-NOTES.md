# KDEGlance 2.2.0

Select a file in Dolphin and press **Space**. You can now copy a passage from a PDF, browse slides or check a spreadsheet without leaving the preview.

## Added

- Audio and video remember your last explicit Play or Pause choice independently, even after a restart.
- Drag to select text in plain text, Markdown, PDFs and converted Office documents. Press **Ctrl+C** to copy. Scanned pages need a text layer. Use **Alt+drag** to move the window.
- Preview spreadsheets and presentations with LibreOffice Calc and Impress. Wide spreadsheets fit one PDF page per sheet.
- Choose your own previous and next file shortcuts in Settings. Left and Right remain the defaults. The shortcuts apply inside the preview.

## Improved

- Converted Office documents now use the same vertical scrolling acceleration as PDF files.
- If LibreOffice is absent, KDEGlance can use Calligra’s native converter for ODT, DOC, DOCX, ODP and PPT.
- Double-clicking the middle mouse button resets only the current module’s window size, preserving playback and display preferences.

### Experimental feature: Contextual settings

KDEGlance 2.2.0 introduces an experimental contextual settings mode, currently available for PDF previews.

You can now adjust the scrolling speed directly within the preview window without opening a separate settings dialog.

- Press Ctrl+Shift+S to activate settings mode.
- Click anywhere on the document to display the scrolling speed control.
- Adjust the scrolling speed using the slider.
- Changes are saved automatically.
- Press Ctrl+Shift+S again to exit settings mode.

This experimental feature may be extended to other preview modules in future releases.

![PDF scrolling speed control in KDEGlance 2.2.0](docs/presentation/09-pdf-context-desktop.png)

## Packaging and fixes

- Debian/Ubuntu packaging is included, with an amd64 package for Ubuntu 26.04.
- Arch Linux and CachyOS builds now isolate the default application test from desktop MIME associations, including WAV aliases.

## Installation

Download the package matching your system and verify its SHA-256 against **SHA256SUMS**. Restart Dolphin after installation.

- Arch Linux / CachyOS: `sudo pacman -U ./kdeglance-2.2.0-1-x86_64.pkg.tar.zst`. The binary needs x86-64-v3, Qt 6.12.1 or later and compatible rolling libraries. For a native build, use `makepkg -si` in `packaging/arch` at tag v2.2.0.
- Fedora KDE: `sudo dnf install ./kdeglance-2.2.0-1.fc44.x86_64.rpm` for Fedora 44. Use the fc45 package for Fedora 45.
- Ubuntu 26.04: `sudo apt install ./kdeglance_2.2.0-1ubuntu26.04.1_amd64.deb`. Other Debian-based distributions need a native build.

These are unsigned project builds. See VALIDATION.md for platform checks and limitations.

Thanks to @sensorium for the Debian packaging recipe (#7), @guiodic for the Office scrolling fix (#13), and @OuthenticLtd, @Braypolk and @Tuxie for the navigation and playback proposals.
