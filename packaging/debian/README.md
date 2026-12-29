# Debian / Ubuntu — packaging

This is the adaptation of Tim Barrass’s PR #7, based on its f18d952 head.
It is not a Debian archive upload, PPA publication.

## Compatibility

The 2.2.0 package is built and tested in an isolated Ubuntu 26.04 amd64
root filesystem with Qt 6.10.2, KDE Frameworks 6.24 and Dolphin 25.12.3.
The resulting Ubuntu package is not advertised as a tested Debian package.
Other Debian/Ubuntu versions require a native build and their own acceptance.
Qt rejects plugins built with a newer Qt minor; do not copy Arch plugins here.

## Build

Install the packages listed in `control` under Build-Depends. The list includes
KF6 SyntaxHighlighting and Qt 6 image plugins. Node.js is sufficient for the
KWin script tests; node-gyp, xdg-menu and libxdg-menu-data are not required.
No office suite is a build dependency.

Run `bash packaging/debian/build-deb.sh` as a regular user. It works from a Git
checkout or a source archive, stages the recipe as `debian/`, and runs
`dpkg-buildpackage -b -us -uc`. `KDEGLANCE_BUILD_JOBS=6` limits parallel builds.
No tests are bypassed. With no LibreOffice, only office conversion test groups
are skipped. Install optional Writer, Calc and Impress to run those groups too.

## Install and remove

Install the locally built file with `sudo apt install ./kdeglance_2.2.0-1ubuntu26.04.1_amd64.deb`.
LibreOffice Writer/Calc/Impress and Calligra are **Suggests**, not Recommends or
Depends; ordinary apt installation does not pull an office suite in.
Image format plugins, Qt Wayland, Dolphin and KIO-FUSE are runtime dependencies.

Close and reopen Dolphin to load new native plugins. Space works through the
Dolphin hook; the context-menu plugin is included. No global shortcut or
Dolphin shortcut configuration is overwritten. The viewer is D-Bus activated.
The Dolphin hook can prestart it when Dolphin opens (the existing optional
prestart setting). No separate XDG autostart entry is installed, and a root
package script never starts the viewer as a desktop user.

`sudo apt remove kdeglance` removes program integration files and leaves
`~/.config/kdeglance` intact. `purge` also preserves user-owned settings.
The resident viewer is terminated on upgrade/removal so the next request loads
the correct executable; native Dolphin plugins remain mapped until Dolphin exits.

## Integration details

CMake derives the multiarch Qt 6 plugin directory from the build environment.
The package includes the overlay hook, KFileItemAction plugin, D-Bus service,
systemd user unit. Prestart is handled by the Dolphin hook. There is no system service and no
systemd [Install] target to enable.

All three maintainer scripts (prerm, postinst, postrm) are staged. User-manager
reload uses `deb-systemd-invoke --user --no-dbus daemon-reload`, supported by the
required init-system-helpers version. It does not call root's `systemctl --user`
or start a user's viewer. debhelper-generated user-unit bookkeeping is retained.

The full test suite is headless. A rootless namespace installation/lifecycle
check cannot prove real Ubuntu Plasma login/autostart/keyboard behavior. Those
remain explicit manual acceptance items.
