# Bluetooth (WCN3990)

The WCN3990 is a Wi-Fi/BT combo chip — Windows BT support comes from the
**same Qualcomm reference driver packages** as Wi-Fi
([WOA-Project/Qualcomm-Reference-Drivers](https://github.com/WOA-Project/Qualcomm-Reference-Drivers),
`Asus/NovaGo` and `HP/EnvyX2` — SD835 laptops with WCN3990).

> Note: topaz-woa lists BT as "not yet", so its stack is **not** a reference
> here. The SD835 laptop packages are the path.

## How Qualcomm BT works on Windows

| Piece | Role |
|---|---|
| `qcbsub*.sys` / Qualcomm BT filter | vendor bus/filter driver riding on the inbox `BthUcx` (USB/BT class) stack |
| `BthUcx` + inbox Bluetooth stack | Windows' own BT core (pairing, profiles) |
| Firmware | WCN3990 BT firmware (`nvm`/`rampatch` TLV files) loaded by the vendor driver |

The inbox stack does profiles (A2DP, HID, …) once the vendor transport works —
we only need the transport/filter driver + firmware.

## Steps (mirror `../wifi/README.md`)

1. Get the BT sub-package from the same reference driver set (INF names like
   `qcbtc*.inf` / "Qualcomm Bluetooth").
2. Match IDs: the BT function shows up as a **USB device** on WCN3990
   (VID `0x0CF3`, PID in the `0xE3xx` range — confirm from Device Manager or
   `usbview` once USB host works in Windows).
3. Firmware: the package ships `*.tlv`/`*.nvm` files; the INF's `CopyFiles`
   tells you where the driver expects them (`\Windows\System32\drivers\...`).
4. Install with `pnputil /add-driver qcbtc*.inf /install` (test signing on).
5. Pair a mouse/keyboard first (HID is the easiest proof).

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| Unknown USB device | INF IDs don't match the VID/PID — fix step 2 |
| Device starts, no radio | BT firmware TLV/NVM missing (step 3) |
| Radio on, no pairing | inbox BT service stack — check `bthserv`, Event Log |
| BSOD on sleep/wake | power transitions in the vendor filter — disable Modern Standby experiments first |

## Deliverables

- [ ] `NOTES.md`: package version used, VID/PID observed, firmware filenames
- [ ] Working INF patch for lime
- [ ] (Later) UART-vs-USB transport check — WCN3990 BT can appear as USB or
      UART depending on board wiring; USB is the norm on phones
