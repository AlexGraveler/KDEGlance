# KDEGlance 2.2.0 — controls and implementation notes

## Controls

- Audio and video remember explicit Play/Pause separately across files/runs.
  End-of-file, closing and navigation do not rewrite that preference.
- Double middle click clears only the current module's saved size. It preserves
  volume, Play/Pause, rotation, mirror state, document mode and other settings.
- Drag normally to select document text; Ctrl+C copies the text layer. Alt-drag
  requests a compositor window move. Image-only PDFs have no text to copy.
- Record previous/next chords in the existing settings window. Left/Right are
  the defaults. Conflicting viewer commands are rejected; these are not global
  Plasma shortcuts. When reassigned, ordinary arrows remain available to documents.
- PDF prototype only: Ctrl+Shift+S toggles tuning mode, indicated by a small
  dot. Click the PDF scrolling area to open a bottom-centred translucent control row
  with a slider, percentage and reset icon. 100% preserves the existing PDF
  multiplier 54; changes persist. Use the same chord to exit.
  This context mechanism has NOT been extended to other modules: owner approval
  would be required for other modules.

## Office conversion

LibreOffice is preferred and optional. Writer handles documents, Calc handles
XLS/XLSX/XLSM/ODS/OTS/FODS, Impress handles PPT/PPTX/PPTM/PPS/PPSX/ODP/OTP/FODP.
Wide Calc sheets export one PDF page per sheet; use existing zoom/panning.
All pages/slides use the same PDF text selection and continuous view.
Macros and link updates remain disabled in a disposable LibreOffice profile.

If LibreOffice is absent, a native calligraconverter may handle only the tested
ODT/DOC/DOCX/ODP/PPT formats. In Calligra 26.12 the tested PPTX became an empty
PDF and wide spreadsheets lost content; those importers are deliberately excluded.
No Calligra service/server is started and no office suite is installed by default.
OpenOffice/OnlyOffice were investigated, but no verified lightweight equivalent
batch exporter was available; they are not advertised as working backends.

## Changes reviewed

PR #13's OfficeView PDF wheel acceleration is integrated and checked against the
standalone PDF view. PR #5's private geometry-based up/down model access was not
copied; PR #9's fixed arrow-pair option was generalized to recorded QKeySequences.
PR #7 was corrected locally: staging all maintainer scripts, missing KF6 syntax
build dependency, Qt 6 image plugins, optional offices, and correct user-manager
reload.

## DefaultOpenTest / Issue #10

The issue log shows a real Haruna launch for WAV in a test intended to launch a
capture handler. The old test registered audio/x-wav only, inherited system XDG
configuration/application directories and checked the handler for PNG only.
This host resolves WAV as audio/vnd.wave. The test now registers canonical MIME
names and aliases, writes desktop-specific associations, isolates external XDG
application/configuration roots, supplies a tiny build-only menu and asserts the
actual WAV handler. Production default-opening behavior is unchanged.
The original failure did not reproduce on the current host, including a foreign
association fixture. Therefore its exact triggering distro configuration remains
unconfirmed; the corrected tests remove the observed external-app escape path.

## Acceptance limits

Automated Qt input is not a physical Wayland seat gesture. Manually check smooth
Alt-drag, edge resize with/without Alt, text drag/copy, navigation chords, paused
first video frame and long sessions with real input. Real Ubuntu Plasma login,
Dolphin prestart and physical shortcuts require a separate graphical test.
