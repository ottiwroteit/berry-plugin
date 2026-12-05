#!/bin/bash
set -e

# Sign Berry.aaxplugin for Regular Pro Tools using PACE Eden wraptool.
#   - PACE signing iLok account: otti_signing (signs the AAX binary)
#   - Daily Pro Tools iLok account: j6bateast (runs Regular Pro Tools with signed plugins)
# Usage:
#   export ILOK_ACCOUNT="otti_signing"
#   export ILOK_WCGUID="<your-PACE-wcguid-from-Avid-developer-portal>"
#   export APPLE_SIGN_ID="Developer ID Application: Your Name (TEAMID)"   # optional
#   ./sign_aax_macos.sh

AAX_BUNDLE="${1:-/Library/Application Support/Avid/Audio/Plug-Ins/Berry.aaxplugin}"
WRAPTOOL="${PACE_WRAPTOOL:-/Applications/PACEAntiPiracy/Eden/Fusion/Current/bin/wraptool}"
ILOK_ACCOUNT="${ILOK_ACCOUNT:-otti_signing}"

if [ ! -d "${AAX_BUNDLE}" ]; then
  echo "Error: AAX bundle not found at: ${AAX_BUNDLE}"
  echo "Build it first with: AAX_SDK_PATH=/path/to/AAX_SDK ./build_macos.sh"
  exit 1
fi

if [ ! -x "${WRAPTOOL}" ]; then
  echo "Error: PACE wraptool not found at: ${WRAPTOOL}"
  echo "Install PACE Eden Signing Tools from your Avid Developer portal, or set PACE_WRAPTOOL=/path/to/wraptool"
  exit 1
fi

if [ -z "${ILOK_WCGUID:-}" ]; then
  echo "Error: ILOK_WCGUID is not set."
  echo "Export ILOK_WCGUID=<your-wcguid-from-PACE/Avid> (with your ${ILOK_ACCOUNT} iLok plugged in) and re-run."
  exit 1
fi

echo "=== Signing Berry.aaxplugin for Regular Pro Tools (account: ${ILOK_ACCOUNT}) ==="
SIGN_ARGS=(
  sign
  --verbose
  --account "${ILOK_ACCOUNT}"
  --wcguid "${ILOK_WCGUID}"
  --in "${AAX_BUNDLE}"
  --out "${AAX_BUNDLE}"
)

if [ -n "${APPLE_SIGN_ID:-}" ]; then
  SIGN_ARGS+=(--signid "${APPLE_SIGN_ID}")
fi

"${WRAPTOOL}" "${SIGN_ARGS[@]}"

echo ""
echo "Signed! Verify with:"
echo "  \"${WRAPTOOL}\" verify --verbose --in \"${AAX_BUNDLE}\""
echo "Berry.aaxplugin is now ready to load in Regular Pro Tools alongside Waves & Antares Auto-Tune."
