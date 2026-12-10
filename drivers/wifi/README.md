# Wi-Fi (WCN3990) — integration guide

**Do not write this driver from scratch.** A native 802.11 NDIS miniport is a
multi-year project; Qualcomm already shipped one for the *identical* WCN3990
chip on Windows-on-Arm laptops, and those packages are signed and archived.

## Where the drivers come from

[WOA-Project/Qualcomm-Reference-Drivers](https://github.com/WOA-Project/Qualcomm-Reference-Drivers)
— signed reference driver packages pulled from Windows Update.

| Folder in that repo | Device | Chip |
|---|---|---|
| `Asus/NovaGo` | Asus NovaGo TP370QL | Snapdragon 835 + **WCN3990** |
| `HP/EnvyX2` | HP Envy x2 12-e0xx | Snapdragon 835 + **WCN3990** |

Both contain the Qualcomm WLAN (and Bluetooth) driver packages exactly as
Windows Update ships them — digitally signed, pulled with their `refresh.cmd`.

Newer folders (`7280_WINDOWS_CLS`, `8480_CRD`, …) are for SD7c/SD8cx-class
SoCs — useful later for audio reference, **not** for WCN3990 Wi-Fi.

## Steps

1. **Get the package**: clone the reference repo (or browse `Asus/NovaGo`) and
   locate the WLAN driver set (INF + SYS + mui, typically under a
   `qcwlan*`/`Wlan`-named folder — the exact name changes per release).
2. **Dump the ACPI identity of your WLAN device**: on Windows (once the UEFI
   boots), check Device Manager → unknown device, or from the firmware side
   inspect the stock Android ACPI tables (`/sys/firmware/acpi/tables` on a
   rooted Linux boot) for the WLAN node (usually under a PCIe root port on
   bengal-class platforms — **confirm for SM6115**, do not assume).
3. **Match the INF**: edit the `[Manufacturer]`/`[Models]` section so the
   hardware/compatible ID from step 2 is listed. The .sys itself usually needs
   no changes — Qualcomm drivers probe the chip, not the board.
4. **Make the firmware visible**: the driver loads WLAN firmware (`.bin`) from
   the driver package or `\Windows\System32\drivers\qcwlan*.bin`-style paths —
   check the INF `CopyFiles` section. On some builds firmware comes from the
   phone's stock `modem`/`wlan` partitions instead; if the driver starts but
   no adapter appears, firmware provisioning is the first suspect.
5. **Install** (test-signing on):
   ```cmd
   pnputil /add-driver qcwlan*.inf /install
   ```
6. **Bluetooth bonus**: WCN3990 is a Wi-Fi/BT combo — the same reference
   packages include the Qualcomm BT filter/driver. Do it as a follow-up.

## Troubleshooting matrix

| Symptom | Likely cause |
|---|---|
| Device Manager: code 28/39 | INF IDs don't match ACPI HID — fix step 3 |
| Driver starts, no adapter | Firmware blob missing/failed to load (step 4) |
| Adapter up, no scan | RF/board data (BD/wlan mac) not provisioned — check driver logs |
| BSOD on load | Version mismatch vs Windows build — try the other device's package |

## Deliverables for this repo

- [ ] Working INF patch (keep the original, add a `lime` model line; note the
      source package version in a comment)
- [ ] A short `NOTES.md` here recording: package version used, ACPI IDs seen,
      what worked / what didn't
- [ ] (Optional) Script to fetch + extract the upstream package automatically
