# Install Lime WOA drivers from drivers\dist\ (run as Administrator).
# Usage: .\install_drivers.ps1
$ErrorActionPreference = "Stop"

$DistDir = Join-Path $PSScriptRoot "dist"
if (-not (Test-Path $DistDir)) {
    throw "dist\ not found. Run .\build_drivers.ps1 first."
}

$Infs = Get-ChildItem -Path $DistDir -Filter *.inf
if (-not $Infs) {
    throw "No .inf files in $DistDir"
}

foreach ($inf in $Infs) {
    Write-Host "Installing $($inf.Name) ..."
    & pnputil /add-driver $inf.FullName /install
    if ($LASTEXITCODE -ne 0) {
        Write-Warning "pnputil failed for $($inf.Name) (exit $LASTEXITCODE)"
    }
}

Write-Host "Done. Reboot to bind drivers."
