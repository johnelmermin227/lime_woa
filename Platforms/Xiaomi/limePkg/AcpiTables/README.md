# Generated ACPI AML Output Directory

Compiled `.aml` tables (`ssdt-buses.aml`, `ssdt-battery.aml`, `ssdt-touch.aml`,
`ssdt-gpu.aml`, `ssdt-wlan.aml`, `ssdt-audio.aml`) are placed here automatically by
`Platforms/Xiaomi/limePkg/DeviceBuild.py` (`PlatformPreBuild`) from the source
files in `drivers/acpi/*.asl`, or manually via `drivers/acpi/build_acpi.sh`
(or `build_acpi.ps1`).

Generated `.aml` binaries are ignored by `.gitignore`; edit `drivers/acpi/*.asl`
as the single source of truth.
