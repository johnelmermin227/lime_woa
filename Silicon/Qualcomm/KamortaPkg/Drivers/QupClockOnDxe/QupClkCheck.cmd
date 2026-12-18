@echo off
rem ====================================================
rem  QupClkCheck.cmd - read the QupClockOnDxe marker.
rem  Run on the PHONE, in an ADMINISTRATOR CMD.
rem  No PowerShell / .NET / Python needed.
rem ====================================================
mountvol S: /s >nul 2>&1
if not exist S:\QUPCLK.TXT goto missing
echo === QUPCLK.TXT on the System ESP ===
type S:\QUPCLK.TXT
echo.
echo =====================================
goto cleanup
:missing
echo QUPCLK: NOT FOUND - no S:\QUPCLK.TXT on the System ESP.
echo         * Run this as Administrator.
echo         * If you booted firmware built BEFORE this marker existed,
echo           rebuild with the new QupClockOnDxe and fastboot boot it.
echo         * If drive letter S: is in use on this install, edit the
echo           two lines above and retry with a free letter e.g. W:
:cleanup
mountvol S: /d >nul 2>&1
