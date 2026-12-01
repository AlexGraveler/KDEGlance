# KDEGlance 2.1.1 release validation

Date: 2026-12-01. Release base: v2.1.0, with its approved presentation assets.
Application changes are limited to the accepted initial-presentation fixes in
ViewerApp/PreviewWindow and their regression tests. UI and feature code is retained.

Regression coverage exercises normalized KWin captions through real asynchronous
D-Bus calls, unchanged original paths/titles, stale-caption rejection, cold and
reopened windows, navigation, and acknowledgement-before-configure ordering.
The accepted fix passed all 18 local CTest suites and 192 native Wayland
open/navigation checks, including the original leading-space JPEG. A dedicated
Dolphin passed 29 installed-service checks, including 12 repeated Space opens.
Desktop input in those checks is synthetic Qt input, not physical-seat acceptance.

Final release-package build/test logs, exact per-platform results, artifact hashes
and limitations are attached as VALIDATION.md and SHA256SUMS to v2.1.1.
A package is reported as built only when its actual build and tests succeed.
Fedora container checks do not constitute native Fedora Plasma desktop acceptance.
The CachyOS binary requires x86-64-v3, Qt >= 6.12.1 and compatible rolling libraries.
LibreOffice remains optional. Approved screenshots are copied byte for byte.
