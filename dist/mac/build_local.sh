#!/bin/sh
# Build qBittorrent.app from this checkout using Homebrew dependencies.
#   brew install qtbase qtsvg qttools libtorrent-rasterbar boost openssl@4 ninja ccache
# Usage: dist/mac/build_local.sh [--bundle]
#   --bundle  build the app for everyday use in build-release/: without the Web UI, plugins and stack trace,
#             and with the dependencies linked into the program. It starts faster and `brew upgrade` cannot break it.
#             The first build also compiles Qt and libtorrent, which takes several minutes.
# Set JOBS to limit the number of parallel compile jobs.
set -eu

case "$#:$*" in
0:)
    bundle=
    ;;
1:--bundle)
    bundle=1
    ;;
*)
    echo "Usage: $0 [--bundle]" >&2
    exit 2
    ;;
esac

root=$(cd "$(dirname "$0")/../.." && pwd)
build="$root/build${bundle:+-release}"
app="$build/qbittorrent.app"
prefix=$(brew --prefix)
jobs=${JOBS:-$(sysctl -n hw.ncpu)}

# let separate checkouts share the same compiler cache
export CCACHE_BASEDIR="$root" CCACHE_NOHASHDIR=1

# configure <source> <build> [options]
configure()
{
    source=$1
    target=$2
    shift 2
    mkdir -p "$target"
    cmake -S "$source" -B "$target" -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_CXX_COMPILER_LAUNCHER=ccache \
        -DCMAKE_OBJCXX_COMPILER_LAUNCHER=ccache \
        -DCMAKE_OSX_DEPLOYMENT_TARGET="$(sw_vers -productVersion | cut -d. -f1).0" \
        "$@" > "$target/configure.log" 2>&1 \
        || { tail -40 "$target/configure.log"; exit 1; }
}

# build_static <Homebrew formula> [options]: install a static library into $deps
build_static()
{
    formula=$1
    shift
    archive=$(brew --cache --build-from-source "$formula")
    patch="$root/dist/mac/$formula.patch"
    # headers of Boost end up in both libtorrent and the app, so they must have the same version
    stamp="$deps/${archive##*--}-$(brew list --versions boost | tr ' ' -)"
    if [ -e "$patch" ]
    then
        stamp="$stamp-patch-$(cksum < "$patch" | cut -d ' ' -f 1)"
    fi
    stamp="$stamp.done"
    if [ -e "$stamp" ]
    then
        return
    fi

    # Homebrew verifies the checksum
    brew fetch --build-from-source "$formula"
    rm -rf "$deps/$formula"
    mkdir -p "$deps/$formula/source"
    tar -xf "$archive" -C "$deps/$formula/source" --strip-components 1
    if [ -e "$patch" ]
    then
        patch -d "$deps/$formula/source" -p1 < "$patch"
    fi
    configure "$deps/$formula/source" "$deps/$formula/build" \
        -DBUILD_SHARED_LIBS=OFF \
        -DCMAKE_INSTALL_PREFIX="$deps/prefix" \
        -DCMAKE_PREFIX_PATH="$deps/prefix;$prefix/opt/openssl@4;$prefix/opt/boost" \
        -DOPENSSL_USE_STATIC_LIBS=ON "$@"
    cmake --build "$deps/$formula/build" -j "$jobs"
    cmake --install "$deps/$formula/build" > /dev/null
    rm -rf "$deps/$formula"
    touch "$stamp"
}

if [ -n "$bundle" ]
then
    deps="$build/deps"

    # Without the features that qBittorrent does not use, and with the copies of small libraries that come with Qt
    build_static qtbase \
        -DQT_NO_APPLE_SDK_AND_XCODE_CHECK=ON -DQT_ALLOW_SYMLINK_IN_PATHS=ON \
        -DQT_BUILD_EXAMPLES=OFF -DQT_BUILD_TESTS=OFF \
        -DFEATURE_openssl_linked=ON -DFEATURE_framework=OFF \
        -DFEATURE_brotli=OFF -DFEATURE_dbus=OFF -DFEATURE_freetype=OFF -DFEATURE_glib=OFF -DFEATURE_gssapi=OFF \
        -DFEATURE_icu=OFF -DFEATURE_libb2=OFF -DFEATURE_opengl=OFF -DINPUT_opengl=no -DFEATURE_printsupport=OFF \
        -DFEATURE_sql_mysql=OFF -DFEATURE_sql_odbc=OFF -DFEATURE_sql_psql=OFF -DFEATURE_testlib=OFF \
        -DFEATURE_vulkan=OFF -DFEATURE_zstd=OFF \
        -DFEATURE_system_doubleconversion=OFF -DFEATURE_system_harfbuzz=OFF -DFEATURE_system_jpeg=OFF \
        -DFEATURE_system_libb2=OFF -DFEATURE_system_libmd4c=OFF -DFEATURE_system_pcre2=OFF \
        -DFEATURE_system_png=OFF -DFEATURE_system_sqlite=OFF
    build_static qtsvg \
        -DQT_NO_APPLE_SDK_AND_XCODE_CHECK=ON -DQT_ALLOW_SYMLINK_IN_PATHS=ON \
        -DQT_BUILD_EXAMPLES=OFF -DQT_BUILD_TESTS=OFF
    build_static libtorrent-rasterbar -DCMAKE_CXX_STANDARD=20 -Dencryption=ON

    # the translation tools still come from Homebrew
    set -- -DWEBUI=OFF -DPLUGINS=OFF -DSTACKTRACE=OFF \
        -DCMAKE_PREFIX_PATH="$deps/prefix;$prefix/opt/openssl@4;$prefix/opt/boost" \
        -DQT_ADDITIONAL_PACKAGES_PREFIX_PATH="$prefix" \
        -DOPENSSL_USE_STATIC_LIBS=ON \
        -DCMAKE_EXE_LINKER_FLAGS=-Wl,-dead_strip
else
    # openssl@4 is what Homebrew links Qt and libtorrent against: mixing two versions in one process is unsafe
    set -- -DCMAKE_PREFIX_PATH="$prefix;$prefix/opt/openssl@4"
fi

# start from a clean app: old files in it would break the signature
rm -rf "$app"
configure "$root" "$build" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON "$@"
cmake --build "$build" -j "$jobs"

if [ -n "$bundle" ]
then
    strip "$app/Contents/MacOS/qbittorrent"
    codesign --force --sign - "$app"
    codesign --verify --strict "$app"

    if otool -L "$app/Contents/MacOS/qbittorrent" | sed 1d | grep -vE '^[[:space:]]+(/System/|/usr/lib/)'
    then
        echo "The app still depends on other libraries" >&2
        exit 1
    fi
fi
echo "$app"
