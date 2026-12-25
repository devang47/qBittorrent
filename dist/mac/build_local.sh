#!/bin/sh
# Build qBittorrent.app from this checkout using Homebrew dependencies.
#   brew install qtbase qtsvg qttools libtorrent-rasterbar boost openssl@4 ninja ccache
# Usage: dist/mac/build_local.sh [--bundle]
#   --bundle  copy the dependencies into the app, so that `brew upgrade` cannot break it
# Set JOBS to limit the number of parallel compile jobs.
set -eu

root=$(cd "$(dirname "$0")/../.." && pwd)
build="$root/build"
app="$build/qbittorrent.app"
prefix=$(brew --prefix)

# let separate checkouts share the same compiler cache
export CCACHE_BASEDIR="$root" CCACHE_NOHASHDIR=1

# openssl@4 is what Homebrew links Qt and libtorrent against: mixing two versions in one process is unsafe
cmake -S "$root" -B "$build" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CXX_COMPILER_LAUNCHER=ccache \
    -DCMAKE_OBJCXX_COMPILER_LAUNCHER=ccache \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$(sw_vers -productVersion | cut -d. -f1).0" \
    -DCMAKE_PREFIX_PATH="$prefix;$prefix/opt/openssl@4" > "$build.configure.log" 2>&1 \
    || { tail -40 "$build.configure.log"; exit 1; }
rm -f "$build.configure.log"
cmake --build "$build" -j "${JOBS:-$(sysctl -n hw.ncpu)}"

if [ "${1:-}" = "--bundle" ]
then
    "$prefix/bin/macdeployqt" "$app"
    codesign --force --deep --sign - "$app"
    codesign --verify --deep --strict "$app"
fi
echo "$app"
