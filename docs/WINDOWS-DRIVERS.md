# Building, signing and testing Windows drivers for `lime`

## Toolchain (on your Windows PC)

| Tool | Notes |
|---|---|
| Visual Studio 2022 | Desktop C++ workload |
| Windows 11 WDK + SDK | matching versions; KMDF 1.15+ |
| ARM64 target | all driver projects build `ARM64` (the `.vcxproj` files pin it) |

Open `drivers/touch/NvtNt36672a/NvtNt36672a.vcxproj` and build **Release ARM64**.
A `.sys` + `.inf` (+ `.cat` after signing) come out in `ARM64\Release\`.

## Signing (test mode)

Windows won't load unsigned kernel drivers. For experiments:

```powershell
# one-time: enable test signing on the device (needs admin + reboot;
# Secure Boot must be off)
bcdedit /set testsigning on

# create a self-signed code-signing cert and sign the driver
New-SelfSignedCertificate -Type CodeSigningCert -Subject "CN=lime WOA test" -CertStoreLocation Cert:\CurrentUser\My
# note the thumbprint, then:
signtool sign /sha1 <thumbprint> /fd SHA256 NvtNt36672a.sys
```

Production path later: EV-signed catalog + attestation/HLK — out of scope here.

## Installing

```cmd
pnputil /add-driver NvtNt36672a.inf /install
```

Debug output: attach WinDbg (KDNET or USB) or use a DbgView-style tool;
`DbgPrint` from these drivers shows up there. For hard hangs, the UEFI-side
Advanced Logger (see Mu-Silicium) has no view into Windows — use KD.

## Bring-up order on the device

1. **UEFI first**: the ACPI samples in `drivers/acpi/` must be compiled into
   the firmware (Silicium-ACPI → lime tables) so Windows sees the devices.
   Verify with Device Manager (unknown devices with `NOV36672` etc. appear).
2. **SPI controller**: the touch driver needs the Qualcomm SPI (SPB)
   controller driver from the reference packages — install that first and
   confirm the bus appears in Device Manager.
3. **Touch**: install `NvtNt36672a` in polling mode (default). Get frames →
   fix `NVT_XY_LAYOUT` in `NvtProtocol.h` until coordinates are sane → then
   wire the IRQ.
4. **Wi-Fi**: see `drivers/wifi/README.md` (INF adaptation first).
5. **Audio**: see `drivers/audio/README.md` (Stage 0 = USB audio).

## Expected failure modes (read before debugging)

| Symptom | Meaning |
|---|---|
| Code 39/52 on load | signature — check testsigning / `signtool verify` |
| Code 10 on start | driver start failed — chip id check or SPB target open TODOs |
| Code 31/28 | ACPI/INF mismatch — fix `_HID` vs INF hardware ID |
| Coordinates flipped/wrong | `NVT_XY_LAYOUT` wrong — capture a raw frame and adjust |
| Touch works in polling, stops with IRQ | interrupt polarity/mode — check `GpioInt` flags in the SSDT |

## References

- [WOA-Project/Qualcomm-Reference-Drivers](https://github.com/WOA-Project/Qualcomm-Reference-Drivers) — signed Qualcomm reference drivers (SD835/850, SD8cx, SD7c)
- [WOA-Project/FakeTouch](https://github.com/WOA-Project/FakeTouch) — touch driver skeleton
- [WOA-Project/STTouch](https://github.com/WOA-Project/STTouch) / [SynapticsTouch](https://github.com/1010at/SynapticsTouch) — KMDF touch drivers
- Linux [novatek-nvt-ts.c](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/drivers/input/touchscreen/novatek-nvt-ts.c) — NT36672A protocol reference
- WDK docs: KMDF, [VHF](https://learn.microsoft.com/en-us/windows-hardware/drivers/hid/virtual-hid-framework), SPB client drivers, PortCls/`msvad`
