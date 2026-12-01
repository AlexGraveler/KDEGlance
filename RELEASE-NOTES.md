# KDEGlance 2.1.1

Patch release for KDE Plasma 6 / Dolphin.

### Fixed

- Fixed an issue where files with leading whitespace in their names could display an empty, transparent preview window on KDE Plasma Wayland.

## Downloads

- [Arch Linux / CachyOS package](https://github.com/AlexGraveler/KDEGlance/releases/download/v2.1.1/kdeglance-2.1.1-1-x86_64.pkg.tar.zst)
- [Fedora 44 RPM](https://github.com/AlexGraveler/KDEGlance/releases/download/v2.1.1/kdeglance-2.1.1-1.fc44.x86_64.rpm)
- [Fedora 45 RPM](https://github.com/AlexGraveler/KDEGlance/releases/download/v2.1.1/kdeglance-2.1.1-1.fc45.x86_64.rpm)
- [Source archive](https://github.com/AlexGraveler/KDEGlance/releases/download/v2.1.1/kdeglance-2.1.1.tar.gz)
- [Checksums](https://github.com/AlexGraveler/KDEGlance/releases/download/v2.1.1/SHA256SUMS)

Install the matching package with `sudo pacman -U ./kdeglance-2.1.1-1-x86_64.pkg.tar.zst`
or `sudo dnf install ./kdeglance-2.1.1-1.fc44.x86_64.rpm` (use fc45 on Fedora 45).
Restart Dolphin after upgrading. LibreOffice remains optional.

The CachyOS-built Arch binary requires x86-64-v3, Qt >= 6.12.1 and compatible
current rolling libraries. Rebuild from source for other CPU/Qt combinations.
See the attached VALIDATION.md for per-platform results and verification limits.
