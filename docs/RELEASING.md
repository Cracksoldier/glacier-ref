# Releasing Glacier Ref

The [Release workflow](../.github/workflows/release.yml) builds, tests and
packages Glacier Ref on all three platforms (M5.01). Packaging scripts live in
[`packaging/`](../packaging) and also run outside CI.

| Package | Script | Runner | Contents |
| --- | --- | --- | --- |
| `glacier-ref-<version>-windows-x64.zip` | `packaging/windows/stage.ps1` | `windows-2025`, MSVC, Qt pin | `cmake --install`, `windeployqt` (no translations, no Mesa or D3D compiler), the MSVC runtime copied app-locally, `LICENSE.txt`, `THIRD_PARTY_NOTICES.md` |
| `glacier-ref-<version>-linux-x86_64.AppImage` | `packaging/linux/build-appimage.sh` | `ubuntu-24.04`, GCC 14, Qt pin | linuxdeploy with its Qt plugin; xcb plus the native Wayland platform plugins and their shell, decoration and graphics plugins; desktop entry and icon |
| `glacier-ref-<version>-linux-x86_64.deb`, `.rpm` | `packaging/linux/build-native-packages.sh` (from the AppImage's AppDir) | `ubuntu-24.04` (same job as the AppImage) | the deployed tree in `/opt/glacier-ref` (bundled Qt and plugins, `qt.conf`), launcher `/usr/bin/glacier-ref` (ignores `QT_PLUGIN_PATH`), desktop entry, icon, MIME type, AppStream data and notices in `/usr/share`; deb `Depends` from `dpkg-shlibdeps`, rpm `Requires` generated from the ELF files, bundled libraries neither provided nor required |
| `glacier-ref-<version>-linux-x86_64.pkg.tar.zst` | `packaging/arch/PKGBUILD.in` | `archlinux:base-devel` container | built from source against Arch's Qt; `check()` runs the full test suite; `namcap`; depends on `qt6-base`, `qt6-svg`, `qt6-imageformats` (the Wayland client is part of `qt6-base` since Qt 6.10) |
| `glacier-ref-<version>-linux-x86_64.flatpak` | `packaging/linux/flatpak/io.github.cracksoldier.GlacierRef.yml` | flatpak-builder action in the KDE 6.11 container | KDE runtime 6.11 (Qt 6.11.3, fetched from Flathub on install); no network permission, `--filesystem=home`; desktop entry, icon, MIME type and AppStream data |
| `glacier-ref-<version>-macos-arm64.dmg` | `packaging/macos/build-dmg.sh` | `macos-15`, Apple Clang, Qt pin | `Glacier Ref.app` staged with `macdeployqt`, ad-hoc signed, an Applications link, `LICENSE.txt` |

Each job first runs the full test suite (both locales) on the Release build,
then packages, then smoke-tests the package **with the CI Qt directory moved
away and an empty environment**: `--version`, `--check-image-formats` (every v1
format, WebP and TIFF included, decoded through the shipped plugins) and
`--platform-info` (the platform plugin loads; xvfb on Linux). The packaging
scripts also fail if a required plugin or library is missing from the package.
The Flatpak is built with the test suite inside the SDK sandbox (no network),
installed from the bundle, checked for the absence of network permission and
smoke-tested the same way.

**Linux baseline:** Ubuntu 24.04, so the AppImage needs glibc 2.39 or newer
(Fedora 40+, Ubuntu 24.04+, current Arch/CachyOS). The Qt pin itself is built
on RHEL 9.6. **macOS:** Apple Silicon only (minimum macOS as required by the Qt pin), ad-hoc signed, not notarized.

## Tester builds

1. Make sure `main` is green in CI.
2. Tag the commit and push the tag. The version must start with the
   `project(VERSION …)` in `CMakeLists.txt`; add a suffix for test builds:

   ```sh
   git tag -a v0.1.0-test.1 -m "Glacier Ref 0.1.0-test.1"
   git push origin v0.1.0-test.1
   ```

3. The workflow creates a **draft** release with the three packages,
   `SHA256SUMS.txt` and the notes from
   [`packaging/release-notes.md`](../packaging/release-notes.md). Versions
   below 1.0 and versions with a suffix are marked as pre-releases.
4. Check the draft on GitHub (Releases), then **Publish release**. Testers
   download from the release page without a GitHub account.

Re-running the workflow for the same tag replaces the assets of the existing
release. A manual run (**Actions ▸ Release ▸ Run workflow**) builds
`<version>-dev.<commit>` packages as run artifacts only (14 days, GitHub login
needed to download) and creates no release.

### Native package versions

Package managers order versions differently, so the workflow maps the
release version (`version` job):

| Release version | deb / rpm | pacman |
| --- | --- | --- |
| `0.1.0-test.5` | `0.1.0~test.5` (sorts before `0.1.0`) | `0.1.0test_5` (sorts before `0.1.0`) |
| `0.1.0` | `0.1.0` | `0.1.0` |

The downloadable files keep the release version in their names
(`glacier-ref-0.1.0-test.5-linux-x86_64.deb`).

### Native package checks

- **deb/rpm** (`native-smoke`): installed with the distribution's resolver in
  clean `ubuntu:24.04`, `ubuntu:26.04`, `debian:13`, `fedora:latest` and
  `opensuse/tumbleweed` containers, which proves the declared dependencies;
  then `--check-image-formats` (plugin paths must be inside `/opt/glacier-ref`),
  `--version` and `--platform-info` offscreen; then removal must leave nothing.
  Before that, the build script fails if any bundled ELF file has an
  unresolved library (`ldd`), if the rpm lacks automatic requirements, or if
  it would provide or require the bundled Qt.
- **Arch**: `makepkg` runs the test suite against Arch's Qt and `namcap`
  errors fail the job. The package is then installed by `pacman -U` in clean
  `archlinux:latest` and `cachyos/cachyos-v3:latest` containers (dependencies
  resolved from the repositories), checked for unresolved libraries, the
  license files and every image format, smoke-tested and removed.

Unsupported (glibc older than 2.39): Debian 12, Ubuntu 22.04, openSUSE Leap 15.
Use the Flatpak there.

## Pins

Packaging tools are pinned to exact releases and verified by SHA-256 in the
scripts; GitHub Actions are pinned by commit (see [TOOLCHAIN.md](TOOLCHAIN.md)).

## Not yet covered (M5)

- Flathub submission (a separate maintainer step, spec §6).
- AUR publication of `packaging/arch/PKGBUILD.in` with the GitHub tag tarball (maintainer step, needs an AUR account).
- Windows installer (Inno Setup, M5.03) and the portable marker for the ZIP
  (M5.04): the ZIP currently keeps its data in the user profile.
- Clean-machine validation on Windows 11, Fedora and macOS (M5.02, M5.05,
  M5.07, M5.10), signing and notarization (M5.08), the complete notices and
  source offer for the bundled Qt (M5.09).
