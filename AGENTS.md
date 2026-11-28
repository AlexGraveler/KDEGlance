# KDEGlance contributor instructions

## Permanent presentation screenshots — explicit owner requirement

`docs/presentation/` contains presentation material individually approved by the
project owner. `approved.json` records the approved files and their SHA-256 hashes.
These are permanent project assets, not generated build/test output.

- Do not regenerate, replace, edit, optimize, crop, recompress, rename or delete an
  approved screenshot unless the owner explicitly instructs that change.
- Builds, tests, updates, packaging and release preparation must never overwrite
  or refresh approved screenshots. A new version is not permission to update them.
- Copy approved assets byte for byte into source archives/install documentation.
  Never use screenshots from a test run to replace these files.
- If an approved asset is missing or its hash differs, report the discrepancy.
  Do not repair it by generating another image or updating its recorded hash.
- Keep technical/test captures under a build/test output directory such as
  `build/.../kdeglance-screenshots/`; keep unapproved presentation candidates under
  `build/presentation-review/`. Neither belongs in `docs/presentation/`.
- Present candidates one at a time and await explicit approval before adding each
  one to `docs/presentation/`, README or the Git repository. Approval of one image
  does not approve another image or changes to previously approved images.
- When a candidate is approved, preserve its exact bytes, record its hash, credit
  and approval in the manifest, and update only the corresponding README entry.
- Retain this policy in subsequent sessions and releases. Application changes
  which make an approved screenshot historical do not authorize replacing it.

The eight files in `docs/screenshots/` are now published compatibility aliases of
approved desktop compositions. `published_aliases` in `approved.json` records the
mapping. These aliases have exactly the same preservation rules as the originals:
never regenerate or replace them automatically, and keep their bytes identical
to the corresponding approved source. Technical captures belong in build outputs,
not in either documentation image directory.

## Presentation style

The owner requires one consistent light appearance for the presentation series.
Use the light KDE/Breeze theme for new captures; do not introduce a dark UI theme.
Previously approved screenshot bytes remain protected by the rules above.

The owner additionally requires the preview to be shown in desktop context,
with the real Dolphin interface visible behind it, as in the supplied reference.
Do not draw or fabricate application UI. Prepare and approve revised compositions
one at a time; preserve the previously approved source captures.

Do not expose the owner's disks, removable drives or hardware volume labels in
presentation captures. Hide Devices and Removable Devices in the dedicated
demonstration Dolphin profile, leaving the owner's normal profile unchanged.
