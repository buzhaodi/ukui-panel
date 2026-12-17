#!/usr/bin/env bash
set -euo pipefail

if [[ $# != 2 ]]; then
    echo "用法：$0 CMake构建目录 输出目录" >&2
    exit 2
fi
script_dir="$(cd "$(dirname "$0")" && pwd)"
source_dir="$(dirname "$script_dir")"
build="$(realpath "$1")"
mkdir -p "$2"
output="$(realpath "$2")"
prefix="$(sed -n 's/^CMAKE_INSTALL_PREFIX:PATH=//p' "$build/CMakeCache.txt")"
[[ "$prefix" == "$HOME/.local/opt/ukui-panel-replacement" ]]
[[ "$(uname -m)" == aarch64 ]]
work="$(mktemp -d "$output/.package.XXXXXX")"
trap 'rm -rf -- "$work"' EXIT
DESTDIR="$work/stage" cmake --install "$build"
package="$work/ukui-panel-replacement-arm64"
mkdir -p "$package/payload/bin" "$package/payload/qml/org/ukui"
stage="$work/stage$prefix"
install -m 755 "$stage/bin/ukui-panel" "$package/payload/bin/"
cp -a "$stage/lib" "$stage/share" "$package/payload/"
cp -a "$work/stage/usr/lib/aarch64-linux-gnu/qt5/qml/org/ukui/." "$package/payload/qml/org/ukui/"
install -m 755 "$script_dir/panelctl" "$package/"
install -m 644 "$source_dir/COPYING" "$script_dir/README.zh-CN.md" "$package/"
printf '%s\n' "$prefix" > "$package/build-prefix"
tar -C "$work" -czf "$output/ukui-panel-replacement-arm64.tar.gz" ukui-panel-replacement-arm64
