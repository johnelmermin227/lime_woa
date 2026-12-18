# Compile custom Xiaomi Redmi 9T (lime) ACPI SSDTs into Platforms\Xiaomi\limePkg\AcpiTables\*.aml
$ErrorActionPreference = "Stop"

$RootDir = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$SrcDir  = Join-Path $RootDir "drivers\acpi"
$OutDir  = Join-Path $RootDir "Platforms\Xiaomi\limePkg\AcpiTables"

$Iasl = Get-Command iasl -ErrorAction SilentlyContinue
if (-not $Iasl) {
    throw "iasl not found in PATH. Install ACPICA tools (https://www.intel.com/content/www/us/en/developer/topic-technology/open/acpica/download.html) or WDK ACPI compiler."
}

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

# Controller namespace must be compiled first for client-table load order.
$Tables = @("ssdt-buses", "ssdt-battery", "ssdt-touch", "ssdt-gpu", "ssdt-wlan", "ssdt-audio")
foreach ($t in $Tables) {
    $src = Join-Path $SrcDir "$t.asl"
    $pfx = Join-Path $OutDir $t
    Write-Host "Compiling $t.asl -> Platforms\Xiaomi\limePkg\AcpiTables\$t.aml"
    & $Iasl.Source -ve -p $pfx $src
    if ($LASTEXITCODE -ne 0) {
        throw "iasl failed on $src (exit $LASTEXITCODE)"
    }
}

Write-Host "Done. Compiled $($Tables.Count) SSDT tables."
