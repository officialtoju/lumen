#!/bin/bash
# Signs the Mac plugin bundles in a folder (.vst3, .component, .app) and, when Apple Developer details are
# available, notarizes and staples them so macOS opens them without a warning.
#
#   tools/mac-sign.sh <folder>
#
# Notarization needs these environment variables (GitHub secrets, see docs/LAUNCH.md):
#   MACOS_CERT_P12        the "Developer ID Application" certificate exported as .p12, then base64 encoded
#   MACOS_CERT_PASSWORD   the password chosen when exporting the .p12
#   APPLE_ID              the Apple ID email of the developer account
#   APPLE_TEAM_ID         the 10-character Team ID
#   APPLE_APP_PASSWORD    an app-specific password made at appleid.apple.com
# Without them the bundles get an ad-hoc signature (the same as before), and macOS shows its warning.
set -euo pipefail
DIR="$1"
shopt -s nullglob
BUNDLES=("$DIR"/*.vst3 "$DIR"/*.component "$DIR"/*.app)

if [ -z "${MACOS_CERT_P12:-}" ] || [ -z "${MACOS_CERT_PASSWORD:-}" ] || [ -z "${APPLE_ID:-}" ] \
   || [ -z "${APPLE_TEAM_ID:-}" ] || [ -z "${APPLE_APP_PASSWORD:-}" ]; then
  echo "No Apple Developer details: ad-hoc signing only (macOS will warn when people open Lumen)."
  for b in "${BUNDLES[@]}"; do codesign --force --deep --sign - "$b"; done
  exit 0
fi

WORK="${RUNNER_TEMP:-/tmp}"
KEYCHAIN="$WORK/lumen-signing.keychain-db"
KCPASS="$(uuidgen)"
echo "$MACOS_CERT_P12" | base64 --decode > "$WORK/lumen-cert.p12"
security create-keychain -p "$KCPASS" "$KEYCHAIN"
security set-keychain-settings -lut 21600 "$KEYCHAIN"
security unlock-keychain -p "$KCPASS" "$KEYCHAIN"
security import "$WORK/lumen-cert.p12" -k "$KEYCHAIN" -P "$MACOS_CERT_PASSWORD" -T /usr/bin/codesign -T /usr/bin/security
security set-key-partition-list -S apple-tool:,apple:,codesign: -s -k "$KCPASS" "$KEYCHAIN" >/dev/null
security list-keychains -d user -s "$KEYCHAIN" $(security list-keychains -d user | tr -d '"')
rm -f "$WORK/lumen-cert.p12"

IDENTITY=$(security find-identity -v -p codesigning "$KEYCHAIN" | grep "Developer ID Application" | head -1 | sed 's/.*"\(.*\)"/\1/')
[ -n "$IDENTITY" ] || { echo "No 'Developer ID Application' certificate found in the .p12"; exit 1; }
echo "Signing as: $IDENTITY"

for b in "${BUNDLES[@]}"; do
  codesign --force --deep --options runtime --timestamp --sign "$IDENTITY" "$b"
  codesign --verify --deep --strict "$b"
done

# notarize: Apple scans the signed bundles and returns a ticket
ZIP="$WORK/lumen-notarize-$$.zip"
ditto -c -k --keepParent "$DIR" "$ZIP"
OUT=$(xcrun notarytool submit "$ZIP" --apple-id "$APPLE_ID" --team-id "$APPLE_TEAM_ID" --password "$APPLE_APP_PASSWORD" --wait 2>&1) || true
echo "$OUT" | sed -E 's/(password|Password)[^ ]*/\1 ***/g'
if ! echo "$OUT" | grep -q "status: Accepted"; then
  ID=$(echo "$OUT" | awk '/id:/ {print $2; exit}')
  [ -z "$ID" ] || xcrun notarytool log "$ID" --apple-id "$APPLE_ID" --team-id "$APPLE_TEAM_ID" --password "$APPLE_APP_PASSWORD" || true
  echo "Notarization was not accepted."
  exit 1
fi
rm -f "$ZIP"

# staple the ticket so it also works offline
for b in "${BUNDLES[@]}"; do xcrun stapler staple "$b"; done
security delete-keychain "$KEYCHAIN" || true
echo "Signed, notarized and stapled."
