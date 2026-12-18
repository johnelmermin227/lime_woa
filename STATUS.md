# Status — Xiaomi Redmi 9T (`lime`)

**SoC:** Qualcomm SM6115 (Snapdragon 662) · **Platform package:**
`Platforms/Xiaomi/limePkg` (Kamorta) · **Upstream state:** Inactive

Original `lime` port by [Robotix](https://github.com/Robotix22/), status
reproduced from [Mu-Silicium `Status.md`](https://github.com/Project-Silicium/Mu-Silicium/blob/main/Status.md)
at base commit `f00902f` (2026-12-06). This repository (lime_woa) is where new
lime development is meant to happen — update this file as things change.

## UEFI Status

| Feature            | Description                              | State |
|:-------------------|:-----------------------------------------|:-----:|
| Display            |                                          | ✅    |
| Internal Storage   |                                          | ✅    |
| Side Buttons       |                                          | ✅    |
| USB Host Mode      |                                          | ❌    |
| USB Device Mode    |                                          | ✅    |
| USB Power Delivery |                                          | ✅    |
| Mass Storage       |                                          | ✅    |
| SD Card            | Tries to Init non-existent eMMC instead? | ❌    |
| Windows Boot       |                                          | ✅    |
| Linux Boot         |                                          | ❌    |

## OS Status — Windows

| Feature              | Description  | State |
|:---------------------|:-------------|:-----:|
| Internal Storage     |              | ✅    |
| SD Card              |              | ❌    |
| Side Buttons         |              | ❌    |
| Proximity Sensor     |              | ❌    |
| Light Sensor         |              | ❌    |
| Accelerometer Sensor |              | ❌    |
| Compass Sensor       |              | ❌    |
| Gyroscope Sensor     |              | ❌    |
| Fingerprint Sensor   |              | ❌    |
| NFC Sensor           |              | ❌    |
| Temperature Sensor   |              | ❌    |
| Battery              | ACPI SSDT + LimeBattery miniclass (PMI632 SPMI v5, ATL LUT) | 🟡 implemented, needs on-device validation |
| USB Host Mode        |              | ✅    |
| USB Device Mode      |              | ❌    |
| USB Power Delivery   |              | ✅    |
| Charging             | SMB5 via SSDT/LimeBattery; set `EnableChargerWdog = 0` in `QcomChargerCfg.cfg` | 🟡 implemented |
| WLAN                 | LimeWifi stage-1 bring-up (WCN3990 SNOC, MPSS PAS 4) | 🟡 stage-1 |
| CPU                  |              | ✅    |
| Touchscreen          | LimeTouch KMDF+VHF (NT36672A SPI, 1080x2340, 10 contacts) | 🟡 implemented |
| Bluetooth            | LimeBt stage-1 (WCN3990 UART3, ROM 0x00000102) | 🟡 stage-1 |
| GPS                  |              | ❌    |
| Speakers             | LimeAudio stage-1 (WCD9375, ADSP PAS 1); PCM needs ADSP CDC-DMA fix | 🟡 stage-1 |
| 3.5mm Audio Jack     |              | ❌    |
| Microphone           |              | ❌    |
| GPU                  | LimeGpu WDDM 1.3 + Mesa freedreno UMD (Adreno 610) | 🟡 implemented |
| Camera               |              | ❌    |
| Mobile Data          |              | ❌    |
| Display              |              | ✅    |
| Vibration            |              | ❌    |

## Custom ACPI & drivers (this branch)

- 6 custom SSDTs in `drivers/acpi/` (including `ssdt-buses.asl` for Qualcomm
  controller namespace and `LIME0001..LIME0006` device tables, rev 2) compiled by
  `DeviceBuild.py` and installed by `LimeAcpiDxe` — see `drivers/README.md`.
- 6 ARM64 drivers in `drivers/` (touch, battery, GPU, Wi-Fi, BT, audio) —
  see `docs/WINDOWS-DRIVERS.md` for build/sign/install.
- Validate ACPI: `python3 scripts/validate_acpi.py`.

## Suggested priorities for lime_woa

1. On-device validation of battery (83% static fix), touch, and GPU bring-up
2. Side buttons under Windows (keypad → ACPI/Windows driver mapping)
3. SD card fix (SDCC init targets eMMC instead of SD)
4. WLAN/BT full NDIS stack (beyond stage-1 bring-up)
5. Audio PCM (ADSP CDC-DMA fix)
