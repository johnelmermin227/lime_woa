# Building, signing and testing Windows drivers for `lime`

## Toolchain (on your Windows PC)

| Tool | Notes |
|---|---|
| Visual Studio 2022 | Desktop C++ workload |
| Windows 11 WDK + SDK | matching versions; KMDF 1.15+ |
| ARM64 target | all driver projects build `ARM64` (the `.vcxproj` files pin it) |

Open `drivers/LimeDrivers.sln` and build **Release ARM64** (all 6 drivers).
A `.sys` + `.inf` (+ `.cat` after signing) come out in `ARM64\Release\`.
Or run `drivers\build_drivers.ps1` to collect packages into `drivers\dist\`.

## Signing (test mode)

Windows won't load unsigned kernel drivers. For experiments:

```powershell
# one-time: enable test signing on the device (needs admin + reboot;
# Secure Boot must be off)
bcdedit /set testsigning on

# create a self-signed code-signing cert and sign the driver
New-SelfSignedCertificate -Type CodeSigningCert -Subject "CN=lime WOA test" -CertStoreLocation Cert:\CurrentUser\My
# note the thumbprint, then:
signtool sign /sha1 <thumbprint> /fd SHA256 LimeTouch.sys
```

Production path later: EV-signed catalog + attestation/HLK — out of scope here.

## Installing

```powershell
# as Administrator, from drivers\dist\
.\drivers\install_drivers.ps1
# or manually:
pnputil /add-driver LimeTouch.inf /install
```

Debug output: attach WinDbg (KDNET or USB) or use a DbgView-style tool;
`DbgPrint` from these drivers shows up there. For hard hangs, the UEFI-side
Advanced Logger (see Mu-Silicium) has no view into Windows — use KD.

## Charger watchdog

The stock `QcomChargerCfg.cfg` (in the `Binaries` submodule) sets
`EnableChargerWdog = 1`, which drops charging after a timeout. Set it to
`0` in your copy of the file (do not modify the submodule in-place for
upstream) so charging stays enabled under Windows.

## Firmware

| File | Used by |
|---|---|
| `novatek_ts_tianma_fw.bin` / `nt33672d_xinli_novatek_ts_fw.bin` (139,264 B) | NT36672A touch (host-download) |
| `a630_sqe.fw` | Adreno 610 CP microcode |
| `a610_zap` (split `.mdt`/`.bNN` + `.mbn`, PAS 13 @ 0x55A15000) | Adreno 610 zap shader |
| WCN3990 Wi-Fi/BT firmware | LimeWifi / LimeBt |

## Registry flags (`C:\lime\`)

| Flag | Driver | Meaning |
|---|---|---|
| `touch.cs` | LimeTouch | SPI chip-select override |
| `touch.force` | LimeTouch | Force polling (ignore IRQ) |
| `touch.poll` | LimeTouch | Poll interval (ms) |
| `gpu.disable` | LimeGpu | Disable GPU, stay on GOP |
| `gpu.600` | LimeGpu | Force 600 MHz |
| `gpu.mhz` | LimeGpu | Frequency override (MHz, ≤950) |
| `gpu.hbb` | LimeGpu | Highest-bank-bit override |
| `gpu.gmem` | LimeGpu | GMEM size override |
| `audio.rpm` | LimeAudio | Opt-in RPM vote (default off) |

## Bring-up order on the device

1. **UEFI first**: custom SSDTs in `drivers/acpi/` are compiled by
   `DeviceBuild.py` and installed by `LimeAcpiDxe`. Verify with Device
   Manager (unknown devices with `LIME0001..LIME0006` appear).
2. **Battery**: install `LimeBattery` (or rely on inbox `cmbatt.sys` via the
   SSDT `_BIF`/`_BST`). Verify charge % tracks the PMI632 QGAUGE.
3. **Touch**: install `LimeTouch` in polling mode (default). Get frames →
   fix coordinates → then wire the IRQ.
4. **Wi-Fi / BT**: install `LimeWifi` / `LimeBt` stage-1 bring-up.
5. **GPU**: install `LimeGpu` + Mesa UMD (`limegpu_d3d10.dll`).
6. **Audio**: install `LimeAudio` stage-1 (USB audio for daily use).

## Expected failure modes (read before debugging)

| Symptom | Meaning |
|---|---|
| Code 39/52 on load | signature — check testsigning / `signtool verify` |
| Code 10 on start | driver start failed — chip id check or SPB target open TODOs |
| Code 31/28 | ACPI/INF mismatch — fix `_HID` vs INF hardware ID |
| Coordinates flipped/wrong | NT36672A slot decode wrong — capture a raw frame and adjust |
| Touch works in polling, stops with IRQ | interrupt polarity/mode — check GSIV 361 wiring |
| Battery stuck at 83% | QGAUGE read failing — check SPMI APID scan / `EnableChargerWdog = 0` |

## References

- [WOA-Project/Qualcomm-Reference-Drivers](https://github.com/WOA-Project/Qualcomm-Reference-Drivers) — signed Qualcomm reference drivers (SD835/850, SD8cx, SD7c)
- [WOA-Project/FakeTouch](https://github.com/WOA-Project/FakeTouch) — touch driver skeleton
- Linux `sm6115.dtsi`, `gpucc-sm6115.c`, `a6xx_gpu.c` — GPU clock/UBWC reference
- `HJD-Dev365/lime-mainline` — hardware behavior reference (clean-room)
- `MakrSas/topaz-woa` — SM6225 WoA patterns (clean-room only)
- WDK docs: KMDF, [VHF](https://learn.microsoft.com/en-us/windows-hardware/drivers/hid/virtual-hid-framework), SPB client drivers, battc miniclass, WDDM 1.3
