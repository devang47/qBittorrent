#!/bin/sh
# Build qBittorrent.app from this checkout using Homebrew dependencies.
#   brew install qtbase qtsvg qttools libtorrent-rasterbar boost openssl@4 ninja ccache
# Usage: dist/mac/build_local.sh [--bundle]
#   --bundle  build the app for everyday use in build-release/: without the Web UI, plugins and stack trace,
#             and with the dependencies copied into the app, so that `brew upgrade` cannot break it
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

if [ -n "$bundle" ]
then
    set -- -DWEBUI=OFF -DPLUGINS=OFF -DSTACKTRACE=OFF -DCMAKE_EXE_LINKER_FLAGS=-Wl,-dead_strip
else
    set --
fi

# a bundled app cannot be updated in place
rm -rf "$app"

# let separate checkouts share the same compiler cache
export CCACHE_BASEDIR="$root" CCACHE_NOHASHDIR=1

# openssl@4 is what Homebrew links Qt and libtorrent against: mixing two versions in one process is unsafe
cmake -S "$root" -B "$build" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CXX_COMPILER_LAUNCHER=ccache \
    -DCMAKE_OBJCXX_COMPILER_LAUNCHER=ccache \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="$(sw_vers -productVersion | cut -d. -f1).0" \
    -DCMAKE_PREFIX_PATH="$prefix;$prefix/opt/openssl@4" "$@" > "$build.configure.log" 2>&1 \
    || { tail -40 "$build.configure.log"; exit 1; }
rm -f "$build.configure.log"
cmake --build "$build" -j "${JOBS:-$(sysctl -n hw.ncpu)}"

if [ -n "$bundle" ]
then
    frameworks="$app/Contents/Frameworks"

    # The used plugins only: Cocoa, native controls, SVG icons, tracker icons, SQLite resume data and HTTPS.
    # Copying them all would also add libraries that nothing uses.
    set --
    for plugin in platforms/libqcocoa styles/libqmacstyle iconengines/libqsvgicon imageformats/libqsvg \
        imageformats/libqico sqldrivers/libqsqlite tls/libqopensslbackend
    do
        file="$app/Contents/PlugIns/$plugin.dylib"
        mkdir -p "${file%/*}"
        install -m 755 "$prefix/share/qt/plugins/$plugin.dylib" "$file"
        set -- "$@" "-executable=$file"
    done

    "$prefix/bin/macdeployqt" "$app" -no-plugins -no-codesign "$@"
    strip "$app/Contents/MacOS/qbittorrent"

    # ICU data for all languages would be a third of the app. Qt needs it only for sorting:
    # keep the common rules, the ones for English are the same
    icudata=$(otool -L "$prefix/lib/QtCore.framework/QtCore" | awk '/libicudata/ { print $1 }')
    icu=${icudata%/lib/*}
    version=${icudata##*/libicudata.}
    version=${version%.dylib}
    data="icudt${version}l.dat"  # ICU requires this name
    symbol="_icudt${version}_dat"
    rm -rf "$build/icu"
    mkdir -p "$build/icu/small"
    offset=$(nm "$icudata" | awk -v symbol="$symbol" '$3 == symbol { print $1 }')
    tail -c "+$((0x$offset + 1))" "$icudata" > "$build/icu/$data"
    "$icu/sbin/icupkg" -l "$build/icu/$data" \
        | grep -vxE '(pool|root)\.res|coll/(pool|root|res_index)\.res|coll/ucadata\.icu' > "$build/icu/unused.txt"
    "$icu/sbin/icupkg" -r "$build/icu/unused.txt" "$build/icu/$data" "$build/icu/small/$data"
    printf '.globl %s\n.const\n.p2align 4\n%s:\n.incbin "%s"\n' "$symbol" "$symbol" "$build/icu/small/$data" \
        | clang -x assembler -dynamiclib -compatibility_version "$version" -current_version "$version" \
            -install_name "@rpath/libicudata.$version.dylib" -o "$frameworks/libicudata.$version.dylib" -

    # macdeployqt leaves some paths of the original libraries
    find "$frameworks" -type f | while read -r file
    do
        otool -l "$file" | awk -v prefix="$prefix/" '($1 == "path") && (index($2, prefix) == 1) { print $2 }' \
            | while read -r rpath; do install_name_tool -delete_rpath "$rpath" "$file"; done
        case "$(otool -D "$file" | sed 1d)" in
        "$prefix"/*)
            install_name_tool -id "@rpath/${file#"$frameworks"/}" "$file"
            ;;
        esac
    done

    codesign --force --deep --sign - "$app"
    codesign --verify --deep --strict "$app"

    if find "$app/Contents" -type f -exec otool -L -l {} + | grep -F "$prefix/"
    then
        echo "The app still depends on Homebrew" >&2
        exit 1
    fi
    if [ ! -d "$frameworks/QtSvg.framework" ]
    then
        echo "QtSvg is missing in the app" >&2
        exit 1
    fi
    # Qt falls back to a wrong order silently
    printf '#include <unicode/ucol.h>\nint main() { UErrorCode e = U_ZERO_ERROR; ucol_open("en_US", &e); return U_FAILURE(e); }' \
        | clang -x c - -I"$icu/include" -L"$icu/lib" -licui18n -licuuc -o "$build/icu/check"
    if ! DYLD_LIBRARY_PATH="$frameworks" "$build/icu/check"
    then
        echo "ICU data of the app does not work" >&2
        exit 1
    fi
    rm -rf "$build/icu"
fi
echo "$app"
