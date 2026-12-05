#!/bin/bash
set -e

# Sign Berry.aaxplugin for Regular Pro Tools using PACE Eden wraptool.
#   - PACE signing iLok account: otti_signing (signs the AAX binary)
#   - Daily Pro Tools iLok account: j6bateast (runs Regular Pro Tools with signed plugins)

AAX_BUNDLE="${1:-/Library/Application Support/Avid/Audio/Plug-Ins/Berry.aaxplugin}"
ILOK_ACCOUNT="${ILOK_ACCOUNT:-otti_signing}"

# Auto-detect PACE wraptool
WRAPTOOL="${PACE_WRAPTOOL:-}"
if [ -z "${WRAPTOOL}" ] || [ ! -x "${WRAPTOOL}" ]; then
  for candidate in \
    "/Applications/PACEAntiPiracy/Eden/Fusion/Current/bin/wraptool" \
    "/Applications/PACEAntiPiracy/Eden/Fusion/Versions/5/bin/wraptool" \
    "/usr/local/bin/wraptool"; do
    if [ -x "${candidate}" ]; then
      WRAPTOOL="${candidate}"
      break
    fi
  done
fi
if [ -z "${WRAPTOOL}" ] || [ ! -x "${WRAPTOOL}" ]; then
  FOUND_WT=$(mdfind 'kMDItemFSName == "wraptool"' 2>/dev/null | head -n 1 || true)
  if [ -n "${FOUND_WT}" ] && [ -x "${FOUND_WT}" ]; then
    WRAPTOOL="${FOUND_WT}"
  fi
fi

if [ ! -d "${AAX_BUNDLE}" ]; then
  echo "Error: AAX bundle not found at: ${AAX_BUNDLE}"
  echo "Build it first with: ./build_macos.sh"
  exit 1
fi

if [ -z "${WRAPTOOL}" ] || [ ! -x "${WRAPTOOL}" ]; then
  echo "Error: PACE wraptool not found. Set PACE_WRAPTOOL=/path/to/wraptool and re-run."
  exit 1
fi

if [ -z "${ILOK_WCGUID:-}" ]; then
  read -r -p "Paste your PACE WCGUID (from PACE Central / Avid Dev Portal): " ILOK_WCGUID
fi

echo "=== Signing Berry.aaxplugin for Regular Pro Tools (PACE account: ${ILOK_ACCOUNT}) ==="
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
echo "Signed! Berry.aaxplugin is now ready to load in Regular Pro Tools (j6bateast iLok)."
