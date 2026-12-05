#!/bin/bash
set -e

echo "=== Building Berry (AAX + VST3 + AU + Standalone) for macOS ==="

if ! command -v cmake >/dev/null 2>&1; then
  echo "CMake not found. Installing via Homebrew..."
  if command -v brew >/dev/null 2>&1; then
    brew install cmake
  else
    echo "Please install Homebrew (https://brew.sh) or CMake first."
    exit 1
  fi
fi

# Auto-detect Avid AAX SDK if AAX_SDK_PATH is not explicitly set
if [ -z "${AAX_SDK_PATH:-}" ] || [ ! -d "${AAX_SDK_PATH}" ]; then
  FOUND_AAX=$(mdfind 'kMDItemFSName == "AAX_SDK*" && kMDItemContentType == "public.folder"' 2>/dev/null | head -n 1 || true)
  if [ -n "${FOUND_AAX}" ] && [ -d "${FOUND_AAX}" ]; then
    AAX_SDK_PATH="${FOUND_AAX}"
  fi
fi

AAX_ARG=""
if [ -n "${AAX_SDK_PATH:-}" ] && [ -d "${AAX_SDK_PATH}" ]; then
  echo "Found Avid AAX SDK: ${AAX_SDK_PATH}"
  AAX_ARG="-DAAX_SDK_PATH=${AAX_SDK_PATH}"
else
  echo "AAX SDK not auto-detected — building VST3 + AU + Standalone."
  echo "Tip: Export AAX_SDK_PATH=/path/to/AAX_SDK if your SDK folder has a custom name."
fi

cmake -B build -DCMAKE_BUILD_TYPE=Release ${AAX_ARG}
cmake --build build --config Release -j"$(sysctl -n hw.ncpu)"

echo ""
echo "Build complete!"
echo "  VST3: ~/Library/Audio/Plug-Ins/VST3/Berry.vst3"
echo "  AU:   ~/Library/Audio/Plug-Ins/Components/Berry.component"
if [ -n "${AAX_ARG}" ]; then
  echo "  AAX:  /Library/Application Support/Avid/Audio/Plug-Ins/Berry.aaxplugin"
  echo ""
  echo "To sign Berry.aaxplugin for Regular Pro Tools (j6bateast iLok), run:"
  echo "  ./sign_aax_macos.sh"
fi
echo ""
echo "Start the Berry Companion (port 8788):"
echo "  cd companion && ./run.sh"
