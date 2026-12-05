#!/usr/bin/env bash
# Builds the .deb and .rpm of Glacier Ref with bundled Qt (M5.12) from the
# AppDir that build-appimage.sh deployed, so they ship exactly the AppImage's
# binaries and plugins.
#
#   packaging/linux/build-native-packages.sh <appdir> <version> <package-version> <output-dir>
#
#   <version>          the release version, for file names (0.1.0-test.5)
#   <package-version>  the deb/rpm version (0.1.0~test.5)
#
# Layout: /opt/glacier-ref/{bin,lib,plugins,share} (the deployed tree, with
# qt.conf), /usr/bin/glacier-ref (launcher), and the desktop entry, icon,
# MIME type, metainfo and docs under /usr/share. Run on the AppImage baseline
# (Ubuntu 24.04) with dpkg-dev, rpm and binutils installed.
set -euo pipefail

die() { echo "build-native-packages: $*" >&2; exit 1; }

[ $# -eq 4 ] || die "usage: $0 <appdir> <version> <package-version> <output-dir>"
appdir=$(realpath "$1")
version=$2
pkgver=$3
mkdir -p "$4"
out=$(realpath "$4")
here=$(cd "$(dirname "$0")" && pwd)
root_dir=$(cd "$here/../.." && pwd)

for tool in dpkg-deb dpkg-shlibdeps rpmbuild readelf ldd; do
    command -v "$tool" > /dev/null || die "$tool is required"
done
[ -x "$appdir/usr/bin/glacier-ref" ] || die "no deployed glacier-ref in $appdir"

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
stage="$work/stage"
opt="$stage/opt/glacier-ref"
id=io.github.cracksoldier.GlacierRef

# --- Staging tree --------------------------------------------------------------
mkdir -p "$opt" "$stage/usr/bin" "$stage/usr/share"
cp -a "$appdir/usr/bin" "$appdir/usr/lib" "$appdir/usr/plugins" "$opt/"
# Everything else linuxdeploy put under usr/share (e.g. license files of
# bundled libraries) stays with the bundle, never in the system's /usr/share.
mkdir -p "$opt/share"
for entry in "$appdir"/usr/share/*; do
    case "$(basename "$entry")" in
        applications | icons | metainfo | mime) ;;
        *) cp -a "$entry" "$opt/share/" ;;
    esac
done
if [ ! -f "$opt/bin/qt.conf" ]; then
    printf '[Paths]\nPrefix = ../\nPlugins = plugins\n' > "$opt/bin/qt.conf"
fi
install -m 0755 "$here/glacier-ref-launcher.sh" "$stage/usr/bin/glacier-ref"
install -Dm 0644 "$appdir/usr/share/applications/$id.desktop" "$stage/usr/share/applications/$id.desktop"
install -Dm 0644 "$appdir/usr/share/icons/hicolor/scalable/apps/$id.svg" \
    "$stage/usr/share/icons/hicolor/scalable/apps/$id.svg"
install -Dm 0644 "$appdir/usr/share/metainfo/$id.metainfo.xml" "$stage/usr/share/metainfo/$id.metainfo.xml"
install -Dm 0644 "$appdir/usr/share/mime/packages/$id.xml" "$stage/usr/share/mime/packages/$id.xml"
docdir="$stage/usr/share/doc/glacier-ref"
install -Dm 0644 "$root_dir/LICENSE" "$docdir/LICENSE"
install -Dm 0644 "$root_dir/THIRD_PARTY_NOTICES.md" "$docdir/THIRD_PARTY_NOTICES.md"
install -Dm 0644 "$root_dir/third_party/qlementine/resources/fonts/inter/OFL.txt" "$docdir/Inter-OFL.txt"
install -Dm 0644 "$root_dir/third_party/qlementine/resources/fonts/roboto-mono/LICENSE-2.0.txt" \
    "$docdir/RobotoMono-Apache-2.0.txt"

# ELF files of the bundle, and every library they need must resolve.
mapfile -t elves < <(find "$opt" -type f -exec sh -c 'head -c 4 "$1" | grep -q "ELF"' _ {} \; -print | sort)
[ ${#elves[@]} -gt 5 ] || die "too few ELF files in the bundle (${#elves[@]})"
missing=$(for f in "${elves[@]}"; do ldd "$f" 2>/dev/null | grep 'not found' | sed "s|^|$f: |"; done || true)
[ -z "$missing" ] || die "unresolved libraries:"$'\n'"$missing"
# Sonames shipped in the bundle (never requested from the system).
mapfile -t bundled < <(for f in "$opt"/lib/*.so*; do
    readelf -d "$f" 2>/dev/null | sed -n 's/.*(SONAME).*\[\(.*\)\]/\1/p'
done | sort -u)
[ ${#bundled[@]} -gt 0 ] || die "no bundled libraries found"

installed_kib=$(du -sk "$stage" | cut -f1)

# --- .deb ------------------------------------------------------------------------
deb_root="$work/deb"
cp -a "$stage" "$deb_root"
mkdir -p "$work/shlibs/debian" "$deb_root/DEBIAN"
printf 'Source: glacier-ref\n\nPackage: glacier-ref\nArchitecture: amd64\n' > "$work/shlibs/debian/control"
# Depends from the ELF files: system libraries map to their packages; the
# bundled ones are found in the bundle and need no package.
if ! shlibs=$(cd "$work/shlibs" && dpkg-shlibdeps -O --ignore-missing-info -l"$deb_root/opt/glacier-ref/lib" \
    "${elves[@]/#$stage/$deb_root}" 2> "$work/shlibdeps.log"); then
    cat "$work/shlibdeps.log" >&2
    die "dpkg-shlibdeps failed"
fi
grep -v 'no dependency information found' "$work/shlibdeps.log" >&2 || true
depends=$(sed -n 's/^shlibs:Depends=//p' <<< "$shlibs")
[ -n "$depends" ] || die "dpkg-shlibdeps found no dependencies"
cat > "$deb_root/DEBIAN/control" << EOF
Package: glacier-ref
Version: $pkgver-1
Architecture: amd64
Maintainer: Cracksoldier <Cracksoldier@users.noreply.github.com>
Installed-Size: $installed_kib
Depends: $depends
Recommends: xdg-utils
Section: graphics
Priority: optional
Homepage: https://github.com/Cracksoldier/glacier-ref
Description: Offline reference board for artists, 3D modelers and designers
 Glacier Ref collects and arranges visual references beside creative tools:
 images, notes and groups on an infinite board, saved as portable files.
 It works fully offline. This package bundles Qt 6 under /opt/glacier-ref.
EOF
echo "build-native-packages: Depends: $depends"
deb="$out/glacier-ref-$version-linux-x86_64.deb"
dpkg-deb --root-owner-group -Zxz --build "$deb_root" "$deb"
if command -v lintian > /dev/null; then
    lintian --no-tag-display-limit "$deb" || true # information only
fi

# --- .rpm ------------------------------------------------------------------------
topdir="$work/rpmbuild"
mkdir -p "$topdir/SPECS"
bundled_regex=$(printf '%s\n' "${bundled[@]}" | sed 's/[.+]/\\&/g' | paste -sd'|')
sed -e "s|@VERSION@|$pkgver|" -e "s|@STAGE@|$stage|" -e "s#@BUNDLED@#$bundled_regex#" \
    "$here/rpm/glacier-ref.spec.in" > "$topdir/SPECS/glacier-ref.spec"
rpmbuild -bb --target x86_64 --define "_topdir $topdir" "$topdir/SPECS/glacier-ref.spec"
built=$(find "$topdir/RPMS" -name '*.rpm' | head -n 1)
[ -n "$built" ] || die "rpmbuild produced no package"
requires=$(rpm -qp --requires "$built")
echo "build-native-packages: rpm Requires:"$'\n'"$requires"
grep -q '^libc\.so\.6' <<< "$requires" || die "the rpm has no automatic library requirements"
if grep -Eq "^($bundled_regex)\(" <<< "$requires"; then
    die "the rpm requires bundled libraries from the system"
fi
if rpm -qp --provides "$built" | grep -q '^libQt6'; then
    die "the rpm claims to provide Qt"
fi
rpm_out="$out/glacier-ref-$version-linux-x86_64.rpm"
mv "$built" "$rpm_out"

echo "build-native-packages: wrote $deb and $rpm_out"
