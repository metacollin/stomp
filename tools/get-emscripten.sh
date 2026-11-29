#!/bin/sh
# Download the Emscripten build tools/emscripten.lock pins for this machine (Linux or macOS,
# x86-64 or arm64), check its sha256, unpack it in DIR (default ~/.cache/stomp-emscripten)
# and write its config. Does nothing if DIR already has that build.
#   tools/get-emscripten.sh [DIR]
# Then: export PATH="DIR/install/emscripten:$PATH" (the Makefile does this itself).
# Elsewhere (Windows), use WSL, or install the same build with emsdk: emsdk install <releases>.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
lock="$here/emscripten.lock"
get() { sed -n "s/^$1=//p" "$lock"; }
version=$(get version)
releases=$(get releases)
dir=${1:-"${XDG_CACHE_HOME:-$HOME/.cache}/stomp-emscripten"}

case "$(uname -s)-$(uname -m)" in
  Linux-x86_64)               os=linux; key=linux-x86_64; file=wasm-binaries.tar.xz ;;
  Linux-aarch64|Linux-arm64)  os=linux; key=linux-arm64;  file=wasm-binaries-arm64.tar.xz ;;
  Darwin-x86_64)              os=mac;   key=mac-x86_64;   file=wasm-binaries.tar.xz ;;
  Darwin-arm64)               os=mac;   key=mac-arm64;    file=wasm-binaries-arm64.tar.xz ;;
  *) echo "No pinned Emscripten build for $(uname -s) $(uname -m). Install it with emsdk: emsdk install $releases" >&2; exit 1 ;;
esac
sum=$(get "$key")
url="https://storage.googleapis.com/webassembly/emscripten-releases-builds/$os/$releases/$file"

for tool in curl tar python3 node; do
  command -v "$tool" > /dev/null || { echo "Emscripten needs $tool on the PATH" >&2; exit 1; }
done
if command -v sha256sum > /dev/null; then check="sha256sum -c -"; else check="shasum -a 256 -c -"; fi

mkdir -p "$dir"
dir=$(cd "$dir" && pwd)
if [ -x "$dir/install/emscripten/emcc" ] && [ "$(cat "$dir/install/emscripten/emscripten-version.txt" 2>/dev/null)" = "$version" ]; then
  echo "Emscripten $version is already in $dir"
else
  echo "Downloading Emscripten $version for $key (about 250 MB) into $dir"
  curl -fL --retry 3 -o "$dir/$file" "$url"
  echo "$sum  $dir/$file" | $check
  rm -rf "$dir/install"
  tar -xJf "$dir/$file" -C "$dir"
  rm -f "$dir/$file"
fi

config="LLVM_ROOT = '$dir/install/bin'
BINARYEN_ROOT = '$dir/install'
NODE_JS = '$(command -v node)'"
if [ "$(cat "$dir/install/emscripten/.emscripten" 2>/dev/null)" != "$config" ]; then
  printf '%s\n' "$config" > "$dir/install/emscripten/.emscripten"
  "$dir/install/emscripten/emcc" --version | head -1
fi
