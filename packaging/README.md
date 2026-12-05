# packaging

Release packaging (milestone M5). All packaging tools are pinned to exact
versions (spec §6). How to cut a tester or release build: [docs/RELEASING.md](../docs/RELEASING.md).

| Path | Produces |
| --- | --- |
| `windows/stage.ps1` | Staged folder and `glacier-ref-<version>-windows-x64.zip` |
| `linux/build-appimage.sh` | `glacier-ref-<version>-linux-x86_64.AppImage` |
| `linux/flatpak/io.github.cracksoldier.GlacierRef.yml` | Flatpak manifest; bundle `glacier-ref-<version>-linux-x86_64.flatpak` (built by the flatpak-builder action) |
| `macos/build-dmg.sh` | Staged `Glacier Ref.app` and `glacier-ref-<version>-macos-arm64.dmg` |
| `linux/build-native-packages.sh` | `.deb` and `.rpm` with bundled Qt in `/opt/glacier-ref`, from the AppImage's AppDir |
| `linux/glacier-ref-launcher.sh` | `/usr/bin/glacier-ref` of the deb/rpm |
| `linux/rpm/glacier-ref.spec.in` | rpm spec template (prebuilt tree, generated requirements) |
| `arch/PKGBUILD.in` | Arch Linux package from source with Arch's Qt (also the AUR template) |
| `release-notes.md` | Notes template for the draft GitHub release |

Still to come: Inno Setup installer and portable marker (Windows).
