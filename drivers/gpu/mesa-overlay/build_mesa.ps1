# Build Mesa freedreno/d3d10umd for Adreno 610 (ARM64) targeting
# max8rr8/mesa@viogpu_win. Requires clang-cl, Meson, Ninja, and the
# Windows SDK. This script does not apply unverified git patches.
$ErrorActionPreference = "Stop"

$MesaUrl = "https://gitlab.freedesktop.org/max8rr8/mesa.git"
$MesaBranch = "viogpu_win"
$MesaDir = Join-Path $PSScriptRoot "mesa"

if (-not (Test-Path $MesaDir)) {
    git clone --branch $MesaBranch --depth 1 $MesaUrl $MesaDir
}

Push-Location $MesaDir
try {
    meson setup build-arm64 `
        --cross-file (Join-Path $PSScriptRoot "meson_cross_arm64.ini") `
        -Dplatforms=windows `
        -Dvulkan-drivers=freedreno `
        -Dfreedreno-dsp-packets=disabled `
        -Db_vscrt=mt
    ninja -C build-arm64
    Write-Host "Mesa build complete. Copy limegpu_d3d10.dll to drivers\dist\."
} finally {
    Pop-Location
}
