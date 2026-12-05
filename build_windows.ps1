param(
    [string]$AaxSdkPath = $env:AAX_SDK_PATH
)

$ErrorActionPreference = "Stop"

Write-Host "=== Building Berry (AAX + VST3 + Standalone) for Windows ==="

$cmakeArgs = @("-B", "build", "-DCMAKE_BUILD_TYPE=Release")
if ($AaxSdkPath -and (Test-Path $AaxSdkPath)) {
    Write-Host "Using AAX SDK at: $AaxSdkPath"
    $cmakeArgs += "-DAAX_SDK_PATH=$AaxSdkPath"
} else {
    Write-Host "AAX_SDK_PATH not set — building VST3 + Standalone."
    Write-Host "Tip: Pass -AaxSdkPath C:\Path\To\AAX_SDK to also build Berry.aaxplugin for Pro Tools Developer."
}

cmake @cmakeArgs
cmake --build build --config Release --parallel

Write-Host ""
Write-Host "Build complete!"
Write-Host "  VST3: C:\Program Files\Common Files\VST3\Berry.vst3"
if ($AaxSdkPath -and (Test-Path $AaxSdkPath)) {
    Write-Host "  AAX:  C:\Program Files\Common Files\Avid\Audio\Plug-Ins\Berry.aaxplugin"
}
