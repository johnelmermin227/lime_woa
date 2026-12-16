# Build all Lime WOA ARM64 drivers (WDK required).
# Usage: .\build_drivers.ps1 [-Configuration Release]
param(
    [string]$Configuration = "Release"
)
$ErrorActionPreference = "Stop"

$Solution = Join-Path $PSScriptRoot "LimeDrivers.sln"
$DistDir  = Join-Path $PSScriptRoot "dist"
New-Item -ItemType Directory -Force -Path $DistDir | Out-Null

$MsBuild = Get-Command msbuild -ErrorAction SilentlyContinue
if (-not $MsBuild) {
    throw "msbuild not found. Install Visual Studio 2022 with WDK 10.0.22621+."
}

& $MsBuild.Source $Solution /p:Configuration=$Configuration /p:Platform=ARM64 /p:ApiValidator_Enable=false
if ($LASTEXITCODE -ne 0) {
    throw "msbuild failed (exit $LASTEXITCODE)"
}

# Collect .sys + .inf + .cat into dist\
Get-ChildItem -Path $PSScriptRoot -Recurse -Include *.sys,*.inf,*.cat |
    Where-Object { $_.FullName -notmatch "\\dist\\" } |
    ForEach-Object { Copy-Item $_.FullName -Destination $DistDir -Force }

Write-Host "Build complete. Packages in $DistDir"
