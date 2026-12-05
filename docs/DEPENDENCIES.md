# Dependency inventory

Milestone M0.04. Update this file whenever a dependency, Qt module, or
runtime plugin is added, removed, or re-pinned. The binary-package inventory
(exact shipped files) is produced in milestone M5.

## Qt modules

| Module | Use | Linked by |
| --- | --- | --- |
| Qt Core | Base types, JSON, UUIDs, settings | all |
| Qt Gui | Images, painting, screens, platform integration | platform, canvas, app |
| Qt Widgets | Main window, QGraphicsView canvas | canvas, app |
| Qt Svg | SVG rendering (after the SVG validation pass, M1.07) | app (runtime), tests |
| Qt Concurrent | Bounded worker jobs for decoding/hashing (M1.08) | required by the spec; first used in M1 |
| Qt Test | Test suite only | tests |

Not used: **Qt Network** (forbidden by the offline requirement), QML/Quick,
Qt DBus (no direct use; Qt Gui may use D-Bus internally on Linux for portals
and accessibility, which is local IPC), private Qt APIs.

## Qt runtime plugins

| Plugin | Provided by | Purpose |
| --- | --- | --- |
| `platforms/wayland`, `xcb` | Qt Base (Qt Wayland client) | Linux windowing |
| `platforms/windows`, `cocoa` | Qt Base | Windows / macOS windowing |
| `platforms/offscreen` | Qt Base | Headless tests |
| `imageformats/qjpeg`, `qgif` | Qt Base | JPEG, GIF |
| `imageformats/qwebp`, `qtiff` | **Qt Image Formats** | WebP, TIFF |
| `imageformats/qsvg` | Qt Svg | SVG |

PNG and BMP decoding are built into Qt Gui. `tests/tst_imageplugins.cpp`
fails if any required format is missing.

Systems may have additional image plugins installed (e.g. KDE's
kimageformats: PSD, AVIF, HEIF, XCF, …). Glacier Ref must not rely on or
silently accept them: imports use an explicit format allowlist (spec §4,
[Architecture](ARCHITECTURE.md#import-format-allowlist)).

## Vendored third-party source

### miniz

| Field | Value |
| --- | --- |
| Version | 3.1.2 |
| Upstream | https://github.com/richgel999/miniz |
| Tag commit | `77d0dce8627735138c51770d1799a1ef48f2117d` |
| Source | Release asset `miniz-3.1.2.zip`, SHA-256 `f0446d863f9c19926ad9483c523fdc42e42b8d4a6a431d27e09d49c79a140d9a` |
| Files | `miniz.c`, `miniz.h`, `LICENSE`, `readme.md`, `ChangeLog.md` (unmodified) |
| License | MIT |
| Build | Static library `glacier::miniz`, C99, with `MINIZ_NO_STDIO` and `MINIZ_NO_ZLIB_COMPATIBLE_NAMES` |

Why miniz: MIT license, deflate built in (no dependency on Qt's private zlib),
archive I/O through callbacks (so saves can go through `QSaveFile`), streaming
single-entry reads, and raw entry copy between archives. `tests/tst_zip.cpp`
verifies these properties and corruption detection.

Why vendored rather than `FetchContent`: builds work offline and inside the
Flatpak builder, which has no network access during the build.

Known issue (3.1.2): when a write fails while an entry is being deflated
(for example on a full disk), `mz_zip_writer_add_mem_ex_v2` returns without
freeing its compressor state. `persistence::ZipWriter` therefore passes its
own allocator, which tracks live blocks and frees any left over when the
writer is destroyed; the vendored source stays unmodified. `tst_atomicsave`
under ASan covers this path. Recheck it when updating miniz.

To update: replace the files from the new release asset, update this table and
`THIRD_PARTY_NOTICES.md`, and run the full test suite including `asan`.

### Qlementine

| Field | Value |
| --- | --- |
| Version | 1.5.2 |
| Upstream | https://github.com/oclero/qlementine |
| Tag commit | `7825161fce66ac5a49bc0ffe39ab13df5ff8ff4a` |
| Source | GitHub archive of that commit, SHA-256 `14b42fd77792eba7cc5095942cdd271b8f2b2480017d4d78ee4e0dc59a621a49` |
| Files | `lib/include`, `lib/src`, `lib/resources` as `include/`, `src/`, `resources/`, plus `LICENSE`, `README.md`, `CHANGELOG.md`; unmodified except two local fixes: a use-after-free when menus and combo-box popups are polished, and fonts registered again for every style instance ([`PATCHES.md`](../third_party/qlementine/PATCHES.md)). Added: `resources/fonts/inter/OFL.txt` (from rsms/inter at the fonts' build commit `9221beed3`) and `resources/fonts/roboto-mono/LICENSE-2.0.txt` |
| License | MIT; bundled fonts Inter 4.001 (SIL OFL 1.1) and Roboto Mono 3.000 (Apache 2.0) |
| Build | Static library `glacier::qlementine` from our own `third_party/qlementine/CMakeLists.txt` (no style plugin, install rules or upstream `-Werror`); needs Qt Core, Widgets, Svg |
| Use | `QlementineStyle` with the Glacier dark theme (`resources/themes/glacier-dark.json`); it registers Inter as the UI font |

### qlementine-icons

| Field | Value |
| --- | --- |
| Version | 1.16.1 |
| Upstream | https://github.com/oclero/qlementine-icons |
| Tag commit | `e7cf96d0c60836b285f117cede9ed8c4113ebfa8` |
| Source | GitHub archive of that commit, SHA-256 `f6a014c57d802469ebed19a736a88e3ee3a65e0630cbbd0ed92ebeb59db3d32f` |
| Files | `sources/include`, `sources/src`, `sources/resources` as `include/`, `src/`, `resources/`, plus `LICENSE`, `README.md`, `CHANGELOG.md` (unmodified) |
| License | MIT |
| Build | Static library `glacier::qlementine_icons` (all SVGs embedded as Qt resources) from our own `third_party/qlementine-icons/CMakeLists.txt` |
| Use | Menu and button icons, tinted from the palette by `app/Icons` |

Both are vendored for the same reason as miniz (offline and Flatpak builds).
Neither uses private Qt APIs or networking. To update: replace the vendored
directories from the new archive, reapply or drop the patches listed in
`third_party/qlementine/PATCHES.md`, check the resource names in the wrapper
`CMakeLists.txt` files against upstream's `.qrc`/CMake, update both tables and
`THIRD_PARTY_NOTICES.md`, and run the full test suite including `asan`.

## Build and CI tools

CMake, Ninja, compilers, aqtinstall, and GitHub Actions are listed with their
pins in [TOOLCHAIN.md](TOOLCHAIN.md). None are shipped.
