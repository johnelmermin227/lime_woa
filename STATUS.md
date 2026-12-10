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
| Battery              |              | ❌    |
| USB Host Mode        |              | ✅    |
| USB Device Mode      |              | ❌    |
| USB Power Delivery   |              | ✅    |
| Charging             |              | ❌    |
| WLAN                 |              | ❌    |
| CPU                  |              | ✅    |
| Touchscreen          |              | ❌    |
| Bluetooth            |              | ❌    |
| GPS                  |              | ❌    |
| Speakers             |              | ❌    |
| 3.5mm Audio Jack     |              | ❌    |
| Microphone           |              | ❌    |
| GPU                  |              | ❌    |
| Camera               |              | ❌    |
| Mobile Data          |              | ❌    |
| Display              |              | ✅    |
| Vibration            |              | ❌    |

## Suggested priorities for lime_woa

1. Battery / charging (SPMI PMIC — see the Kamorta-based `j606f` port's AML work)
2. Touchscreen (TSC0 / I2C HID descriptor in ACPI)
3. Side buttons under Windows (keypad → ACPI/Windows driver mapping)
4. SD card fix (SDCC init targets eMMC instead of SD)
5. WLAN/BT (WCN399x firmware handoff)
