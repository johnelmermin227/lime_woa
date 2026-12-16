# Windows on ARM drivers for `lime` (experimental)

Custom + integrated Windows 10/11 ARM64 drivers for the Xiaomi Redmi 9T
(Qualcomm SM6115 / Snapdragon 662, Kamorta).

| Driver | Hardware | ACPI | Strategy | Status |
|---|---|---|---|---|
| **Touchscreen** | Novatek NT36672A (SPI) | `ACPI\LIME0001` | Custom KMDF+VHF (`touch/LimeTouch/`) — full-duplex GENI SPI, host-download FW | ✅ implemented |
| **Wi-Fi** | Qualcomm WCN3990 | `ACPI\LIME0004` | Stage-1 bring-up (`wifi/LimeWifi/`) — MPSS PAS 4, SNOC, 12 CE IRQs, `\\.\LimeWifi` | ✅ stage-1 |
| **Bluetooth** | WCN3990 BT | `ACPI\LIME0005` | Stage-1 (`bluetooth/LimeBt/`) — GENI UART3, BT_EN GPIO87, `\\.\LimeBt` | ✅ stage-1 |
| **Battery** | PMI632 PMIC (SPMI) | `ACPI\LIME0002` + `ACPI0003` | KMDF battc miniclass (`battery/LimeBattery/`) — SPMI v5 observer, ATL LUT; SSDT also feeds inbox `cmbatt.sys` | ✅ implemented |
| **GPU** | Adreno 610 | `ACPI\LIME0003` | WDDM 1.3 KMD (`gpu/LimeGpu/`) + Mesa freedreno UMD (`gpu/mesa-overlay/`) | ✅ implemented |
| **Audio** | WCD9375 codec + SoundWire | `ACPI\LIME0006` | Stage-1 (`audio/LimeAudio/`) — ADSP PAS 1, WCD9375 reset, WSA8815 probe | ✅ stage-1 |

> These are **experimental** drivers. Test on a device you can recover
> (unlocked bootloader, `fastboot boot`), enable test signing only on a
> dedicated Windows install, and expect blue screens while developing.

## Layout

```
drivers/
├── common/                Shared headers (lime_hw.h, lime_smc.h/.asm, lime_log.h, lime_rpm.h)
├── acpi/                  Custom SSDT sources (ssdt-*.asl) + build scripts
├── touch/LimeTouch/       KMDF+VHF NT36672A touchscreen driver
├── wifi/LimeWifi/         WCN3990 Wi-Fi stage-1 bring-up
├── bluetooth/LimeBt/      WCN3990 BT stage-1 bring-up
├── battery/LimeBattery/   PMI632 battc miniclass battery driver
├── gpu/LimeGpu/           Adreno 610 WDDM 1.3 KMD
├── gpu/mesa-overlay/      Mesa freedreno UMD (max8rr8/mesa@viogpu_win)
├── audio/LimeAudio/       LPASS/WCD9375 stage-1 bring-up
├── LimeDrivers.sln        Visual Studio solution (all 6 drivers)
├── build_drivers.ps1      msbuild wrapper → dist\
└── install_drivers.ps1    pnputil installer
```

Build/sign/test workflow lives in [`../docs/WINDOWS-DRIVERS.md`](../docs/WINDOWS-DRIVERS.md).

## ACPI

Custom SSDTs in `acpi/` are compiled to `Platforms/Xiaomi/limePkg/AcpiTables/*.aml`
by `DeviceBuild.py` (or `acpi/build_acpi.sh`) and installed at boot by
`LimeAcpiDxe` from the `LimeAcpiTables` FREEFORM FFS. Validate with
`python3 scripts/validate_acpi.py`.

## Hardware facts

* **NT36672A** — 65-byte frames, 10 fingers, 1080x2340. FW:
  `novatek_ts_tianma_fw.bin` / `nt33672d_xinli_novatek_ts_fw.bin` (139,264 B).
* **WCN3990** — 2×2 802.11ac + BT5 combo; SNOC 0x0C800000, MSA 0x51900000.
* **WCD9375** — SoundWire codec behind LPASS macro; ADSP PAS 1. PCM requires
  the ADSP CDC-DMA fix (see `audio/LimeAudio/LimeAudio.c`).
* **PMI632** — BN62 6000 mAh HV 4.45 V pack, 5992 mAh FCC, 3870 mV nominal.
* **Adreno 610** — chip 0x06010000, GMEM 0x21000, hbb 14 → UBWC 0x0B,
  300 MHz default / ≤950 MHz cap, zap PAS 13 at 0x55A15000.

## Prior art (read before writing code)

* [WOA-Project/Qualcomm-Reference-Drivers](https://github.com/WOA-Project/Qualcomm-Reference-Drivers) — signed reference drivers
* [WOA-Project/FakeTouch](https://github.com/WOA-Project/FakeTouch) — touch driver skeleton template
* Linux `sm6115.dtsi`, `gpucc-sm6115.c`, `a6xx_gpu.c` — GPU clock/UBWC reference
* `HJD-Dev365/lime-mainline` (GPL-2.0 drivers / MIT docs) — hardware behavior reference (clean-room)
* `MakrSas/topaz-woa` (no root LICENSE) — SM6225 WoA patterns (clean-room only)
