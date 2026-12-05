#!/bin/bash
set -e

echo "=== Building Berry (AAX + VST3 + AU + Standalone) for macOS ==="

if ! command -v cmake >/dev/null 2>&1; then
  echo "CMake not found. Please install Homebrew (https://brew.sh) and run: brew install cmake"
  exit 1
fi

AAX_ARG=""
if [ -n "${AAX_SDK_PATH:-}" ] && [ -d "${AAX_SDK_PATH}" ]; then
  echo "Using AAX SDK at: ${AAX_SDK_PATH}"
  AAX_ARG="-DAAX_SDK_PATH=${AAX_SDK_PATH}"
else
  echo "AAX_SDK_PATH not set — building VST3 + AU + Standalone."
  echo "Tip: Export AAX_SDK_PATH=/path/to/AAX_SDK to also build Berry.aaxplugin for Pro Tools Developer."
fi

cmake -B build -DCMAKE_BUILD_TYPE=Release ${AAX_ARG}
cmake --build build --config Release -j"$(sysctl -n hw.ncpu)"

echo ""
echo "Build complete!"
echo "  VST3: ~/Library/Audio/Plug-Ins/VST3/Berry.vst3"
echo "  AU:   ~/Library/Audio/Plug-Ins/Components/Berry.component"
if [ -n "${AAX_ARG}" ]; then
  echo "  AAX:  /Library/Application Support/Avid/Audio/Plug-Ins/Berry.aaxplugin"
fi
echo ""
echo "Next steps:"
echo "  1. Start the Berry Plugin Companion (first time: cd companion && ./setup.sh):"
echo "     cd companion && ./run.sh"
echo "  2. Open Pro Tools Developer (with your dev iLok) or FL Studio and insert Berry on your vocal track!"
