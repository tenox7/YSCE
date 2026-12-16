#!/bin/bash
# Sign, package and (optionally) notarize YSFlight CE macOS app bundles into a DMG.
#
# Usage: package_dmg.sh <output.dmg> <volume-name> <App1.app> [App2.app ...]
#
# Environment (all optional):
#   MACOS_SIGN_IDENTITY   codesign identity. Default "-" (ad-hoc).
#                         Example: "Developer ID Application: Jane Doe (TEAMID1234)"
#   MACOS_ENTITLEMENTS    entitlements plist. Default: entitlements.plist next to this script.
#   MACOS_NOTARY_PROFILE  notarytool keychain profile (xcrun notarytool store-credentials <name> ...)
#   APPLE_ID, APPLE_TEAM_ID, APPLE_APP_PASSWORD
#                         notarize with these when MACOS_NOTARY_PROFILE is not set (CI use).
# Notarization runs only with a real (non ad-hoc) identity and credentials.
set -euo pipefail

if [ $# -lt 3 ]; then
	echo "usage: $0 <output.dmg> <volume-name> <App.app>..." >&2
	exit 2
fi

DMG="$1"; VOLNAME="$2"; shift 2
HERE="$(cd "$(dirname "$0")" && pwd)"
IDENTITY="${MACOS_SIGN_IDENTITY:--}"
ENTITLEMENTS="${MACOS_ENTITLEMENTS:-$HERE/entitlements.plist}"

if [ "$IDENTITY" = "-" ]; then
	echo "== Ad-hoc signing (set MACOS_SIGN_IDENTITY for Developer ID)"
	SIGN=(codesign --force --sign -)
	SIGN_APP=("${SIGN[@]}")
else
	echo "== Signing with: $IDENTITY (hardened runtime)"
	SIGN=(codesign --force --timestamp --options runtime --sign "$IDENTITY")
	SIGN_APP=("${SIGN[@]}" --entitlements "$ENTITLEMENTS")
fi

STAGE="$(mktemp -d "${TMPDIR:-/tmp}/ysce_dmg.XXXXXX")"
trap 'rm -rf "$STAGE"' EXIT

for APP in "$@"; do
	[ -d "$APP" ] || { echo "missing app bundle: $APP" >&2; exit 1; }
	NAME="$(basename "$APP")"
	echo "== $NAME"
	ditto "$APP" "$STAGE/$NAME"
	# Sign nested code first (plugins, frameworks), then the bundle.
	find "$STAGE/$NAME" -type f \( -name "*.dylib" -o -name "*.so" \) -print0 |
		xargs -0 -r "${SIGN[@]}"
	"${SIGN_APP[@]}" "$STAGE/$NAME"
	codesign --verify --deep --strict "$STAGE/$NAME"
done

ln -s /Applications "$STAGE/Applications"
rm -f "$DMG"
hdiutil create -volname "$VOLNAME" -srcfolder "$STAGE" -ov -format UDZO "$DMG" >/dev/null
"${SIGN[@]}" "$DMG"
echo "== Created $DMG"

if [ "$IDENTITY" = "-" ]; then
	exit 0
fi

NOTARY=()
if [ -n "${MACOS_NOTARY_PROFILE:-}" ]; then
	NOTARY=(--keychain-profile "$MACOS_NOTARY_PROFILE")
elif [ -n "${APPLE_ID:-}" ] && [ -n "${APPLE_TEAM_ID:-}" ] && [ -n "${APPLE_APP_PASSWORD:-}" ]; then
	NOTARY=(--apple-id "$APPLE_ID" --team-id "$APPLE_TEAM_ID" --password "$APPLE_APP_PASSWORD")
else
	echo "== No notary credentials: skipping notarization"
	exit 0
fi

# hdiutil sometimes leaves a diskimages-helper holding the DMG; notarytool then hangs.
for p in $(lsof -t "$DMG" 2>/dev/null); do
	ps -o comm= -p "$p" | grep -q diskimages-helper && { echo "killing stale diskimages-helper $p"; kill -9 "$p"; } || true
done

echo "== Notarizing (this can take a few minutes)"
xcrun notarytool submit "$DMG" "${NOTARY[@]}" --wait
xcrun stapler staple "$DMG"
xcrun stapler validate "$DMG"
spctl --assess --type open --context context:primary-signature -v "$DMG" || true
echo "== Notarized and stapled $DMG"
