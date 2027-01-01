#!/bin/bash
# build.sh DOWNLOADS OUT: win4wine as a part of another package, in the folder OUT,
# which may be moved anywhere. DOWNLOADS keeps the files of the release.
#
# Builds are downloaded, checked against package/SHA256SUMS: those of win4wine's
# release, and this fork's own Wine, which has more patches (README.md here).
#
# It is laid out for nix/sync.sh, which already does what a package needs: the
# programs are the system's, and each user has a copy with their own Windows files.
set -euo pipefail
root=$(cd -- "$(dirname -- "$0")/.." && pwd)
downloads=${1:?usage: package/build.sh DOWNLOADS OUT} out=${2:?usage: package/build.sh DOWNLOADS OUT}
release=v0.22.0 fork=v0.22.0-yesterdesk.1
mkdir -p "$downloads"
while read -r sum name; do
    file=$downloads/$name
    if ! sha256sum --status -c - <<< "$sum  $file" 2>/dev/null; then
        from=win4wine/win4wine/releases/download/$release
        [[ $name != *"$fork"* ]] || from=nmac101/win4wine/releases/download/$fork
        curl -fsSL --retry 3 -o "$file" "https://github.com/$from/$name"
        sha256sum --quiet -c - <<< "$sum  $file"
    fi
done < "$root/package/SHA256SUMS"
rm -rf "$out"
mkdir -p "$out/bin" "$out/w4w/bin" "$out/sources" "$out/labwc"  # (labwc: the Wayland sessions, which are not in it)
for folder in bridge-wm greeter prefix resources scripts session wayland wine xp-explorer; do
    cp -r "$root/$folder" "$out/sources/"
done
install -m755 "$downloads/w4w-linux-amd64" "$out/w4w/bin/w4w"
for part in "bridge-$release" "wine-$fork"; do
    mkdir "$out/${part%%-*}"
    tar -C "$out/${part%%-*}" --strip-components=1 -xJf "$downloads/win4wine-$part-linux-amd64.tar.xz"
done
cp "$root/LICENSE" "$out/"
[[ $("$out/w4w/bin/w4w" patch-state --digest "$root/wine/patches") == "$(cat "$out/wine/win4wine-patches")" ]] ||
    { echo 'The release has another Wine than this checkout: build it (wine/build.sh)' >&2; exit 1; }
program() {
    {
        printf '#!/bin/bash\nset -euo pipefail\npackage=$(dirname "$(dirname "$(readlink -f "$0")")")\n'
        printf 'sources=$package/sources version=%s\n' "$release"
        printf 'w4w=$package/w4w bridge=$package/bridge labwc=$package/labwc wine=$package/wine nix=/nonexistent\n'
        printf 'build=%s\n' "$(cat "$root/package/SHA256SUMS" "$root/scripts/setup.sh" "$root/nix/sync.sh" | sha256sum | cut -c1-16)"
        cat "$root/nix/sync.sh" "${@:2}"
    } > "$out/bin/win4wine-$1"
    chmod 755 "$out/bin/win4wine-$1"
}
program setup "$root/nix/setup.sh"
program session "$root/nix/session.sh"
program wine - <<< 'exec "$tree/.local/bridge/win4wine-wine" "$@"'
