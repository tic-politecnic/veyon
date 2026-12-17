#!/bin/bash
# SPDX-FileCopyrightText: 2026 Jaume Ferrando
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Builds self-contained "Veyon Master.app" and "Veyon Configurator.app" bundles
# from an existing build directory (macOS, Homebrew dependencies).
#
# usage: macos/make-apps.sh [build-dir] [output-dir]

set -euo pipefail

SRC_DIR="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="${1:-$SRC_DIR/build}"
OUT_DIR="${2:-$SRC_DIR/apps}"
STAGE_DIR="$BUILD_DIR/macos-stage"

QT_PREFIX="$(brew --prefix qt)"
QCA_PREFIX="$(brew --prefix qca)"
MACDEPLOYQT="$QT_PREFIX/bin/macdeployqt"
MIN_MACOS="$(sw_vers -productVersion | cut -d. -f1).0"

echo "==> Installing build into staging directory"
rm -rf "$STAGE_DIR"
cmake --install "$BUILD_DIR" --prefix "$STAGE_DIR" >/dev/null

# (the staged executables can't run outside of an app bundle, so read the version from the build)
VERSION="$(sed -n 's/^#define VEYON_VERSION "\(.*\)"$/\1/p' "$BUILD_DIR/core/src/veyonconfig.h")"
VERSION="${VERSION:-0.0.0}"
echo "    version $VERSION"

QCA_OSSL="$(find "$QCA_PREFIX/" -name 'libqca-ossl*.dylib' | head -1)"
if [ -z "$QCA_OSSL" ]; then
	echo "ERROR: QCA OpenSSL plugin (libqca-ossl) not found in $QCA_PREFIX" >&2
	exit 1
fi

# make_app <bundle name> <main executable> <bundle id> <icon file> [additional executables...]
make_app()
{
	local name="$1" main="$2" bundleId="$3" icon="$4"
	shift 4
	local extras=("$@")
	local app="$OUT_DIR/$name.app"
	local contents="$app/Contents"

	echo "==> Creating $name.app"
	rm -rf "$app"
	mkdir -p "$contents/MacOS" "$contents/PlugIns/veyon" "$contents/PlugIns/crypto" "$contents/Resources/translations"

	cp "$STAGE_DIR/bin/$main" "$contents/MacOS/"
	for exe in ${extras[@]+"${extras[@]}"}; do
		cp "$STAGE_DIR/bin/$exe" "$contents/MacOS/"
	done

	# Veyon plugins (libveyon-core goes to Frameworks via macdeployqt, never into the plugin dir)
	find "$STAGE_DIR/lib/veyon" -name '*.dylib' ! -name 'libveyon-core*' -exec cp {} "$contents/PlugIns/veyon/" \;

	# Veyon core library (found by all executables and plugins through their rpaths)
	mkdir -p "$contents/Frameworks"
	cp "$STAGE_DIR/lib/veyon/libveyon-core.dylib" "$contents/Frameworks/"

	# QCA crypto provider (loaded from <libraryPath>/crypto)
	cp "$QCA_OSSL" "$contents/PlugIns/crypto/"

	cp "$STAGE_DIR"/share/veyon/translations/*.qm "$contents/Resources/translations/"

	# keyboard layouts and colour schemes of the Cluster SSH terminals (qtermwidget looks
	# for them in Contents/Resources inside an app bundle)
	if [ -d "$STAGE_DIR/share/veyon/qtermwidget" ]; then
		cp -R "$STAGE_DIR/share/veyon/qtermwidget/kb-layouts" "$STAGE_DIR/share/veyon/qtermwidget/color-schemes" "$contents/Resources/"
	fi
	cp "$SRC_DIR/macos/$icon" "$contents/Resources/"

	cat > "$contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
	<key>CFBundleName</key>
	<string>$name</string>
	<key>CFBundleDisplayName</key>
	<string>$name</string>
	<key>CFBundleIdentifier</key>
	<string>$bundleId</string>
	<key>CFBundleExecutable</key>
	<string>$main</string>
	<key>CFBundleIconFile</key>
	<string>$icon</string>
	<key>CFBundlePackageType</key>
	<string>APPL</string>
	<key>CFBundleShortVersionString</key>
	<string>$VERSION</string>
	<key>CFBundleVersion</key>
	<string>$VERSION</string>
	<key>LSMinimumSystemVersion</key>
	<string>$MIN_MACOS</string>
	<key>NSHighResolutionCapable</key>
	<true/>
	<key>NSPrincipalClass</key>
	<string>NSApplication</string>
	<key>NSLocalNetworkUsageDescription</key>
	<string>Veyon needs access to the local network to connect to the computers in the classroom.</string>
</dict>
</plist>
PLIST

	# deploy Qt and Homebrew libraries for all executables and plugins
	# (Homebrew splits Qt into several kegs, so pass all Qt keg library dirs)
	local deployArgs=(-always-overwrite "-libpath=$contents/Frameworks" "-executable=$contents/Frameworks/libveyon-core.dylib")
	for keg in $(brew list --formula | grep -E '^qt'); do
		if [ -d "$(brew --prefix "$keg")/lib" ]; then
			deployArgs+=("-libpath=$(brew --prefix "$keg")/lib")
		fi
	done
	for exe in ${extras[@]+"${extras[@]}"}; do
		deployArgs+=("-executable=$contents/MacOS/$exe")
	done
	for plugin in "$contents"/PlugIns/veyon/*.dylib "$contents"/PlugIns/crypto/*.dylib; do
		deployArgs+=("-executable=$plugin")
	done
	"$MACDEPLOYQT" "$app" "${deployArgs[@]}" 2>&1 | grep -v -E "^Log:|^ERROR:  using" || true

	echo "    fixing library search paths"
	local machOFiles=()
	while IFS= read -r -d '' f; do
		if file "$f" | grep -q "Mach-O"; then
			machOFiles+=("$f")
		fi
	done < <(find "$contents" -type f -print0)

	# QCA and OpenSSL have their Homebrew plugin/module directories compiled in. Loading plugins from
	# there would pull Homebrew's Qt and OpenSSL into the process (two Qt copies -> crash)
	for binary in "${machOFiles[@]}"; do
		case "$binary" in
			"$contents"/Frameworks/*) perl "$SRC_DIR/macos/neutralize-paths.pl" "$binary" ;;
		esac
	done

	local leaks=0
	for binary in "${machOFiles[@]}"; do
		# drop all rpaths pointing outside the bundle (e.g. Homebrew's Qt), otherwise a second
		# copy of Qt gets loaded, and make sure everything finds the bundled frameworks
		while IFS= read -r rpath; do
			case "$rpath" in
				@*) ;;
				*) install_name_tool -delete_rpath "$rpath" "$binary" 2>/dev/null || true ;;
			esac
		done < <(otool -l "$binary" | awk '/cmd LC_RPATH/ { getline; getline; print $2 }')
		if ! otool -l "$binary" | grep -q "path @executable_path/../Frameworks "; then
			install_name_tool -add_rpath "@executable_path/../Frameworks" "$binary" 2>/dev/null || true
		fi

		# all dependencies must be inside the bundle (ignoring the library's own install name)
		local ownId
		ownId="$(otool -D "$binary" 2>/dev/null | tail -n +2)"
		local deps
		deps="$(otool -L "$binary" | tail -n +2 | grep -vF "${ownId:-<none>} (" | awk '{ print $1 }')"
		local missing=""
		for dep in $deps; do
			case "$dep" in
				/opt/homebrew/*|/usr/local/*|"$STAGE_DIR"*|"$BUILD_DIR"*) missing="$missing $dep" ;;
				@rpath/*|@executable_path/../Frameworks/*)
					local rel="${dep#@rpath/}"
					rel="${rel#@executable_path/../Frameworks/}"
					[ -e "$contents/Frameworks/$rel" ] || missing="$missing $dep" ;;
			esac
		done
		if [ -n "$missing" ]; then
			case "$binary" in
				"$contents"/PlugIns/veyon/*|"$contents"/PlugIns/crypto/*|"$contents"/MacOS/*|"$contents"/Frameworks/*)
					echo "WARNING: $binary has unresolved dependencies:$missing" >&2
					leaks=1 ;;
				*)
					# optional Qt plugin whose Qt module isn't available - not needed by Veyon
					echo "    removing optional Qt plugin $(basename "$binary") (missing:$missing)"
					rm -f "$binary" ;;
			esac
		fi
	done

	# ad-hoc signature (required on Apple Silicon after changing install names)
	while IFS= read -r -d '' binary; do
		if file "$binary" | grep -q "Mach-O"; then
			codesign --force --sign - "$binary" 2>/dev/null
		fi
	done < <(find "$contents/Frameworks" "$contents/PlugIns" "$contents/MacOS" -type f -print0)
	codesign --force --deep --sign - "$app"
	codesign --verify --deep --strict "$app" && echo "    signature OK"

	if [ "$leaks" -ne 0 ]; then
		echo "    WARNING: external library references found (see above)"
	fi
}

mkdir -p "$OUT_DIR"

# veyon-cli is also needed by Veyon Master for saving MAC addresses (Cluster SSH plugin)
make_app "Veyon Master" veyon-master io.veyon.master veyon-master.icns veyon-cli
make_app "Veyon Configurator" veyon-configurator io.veyon.configurator veyon-configurator.icns veyon-cli

echo "==> Done: $OUT_DIR"
du -sh "$OUT_DIR"/*.app
