# Windows on ARM drivers for `lime` (experimental)

Custom + integrated Windows 10/11 ARM64 drivers for the Xiaomi Redmi 9T.

| Driver | Hardware | Strategy | Feasibility |
|---|---|---|---|
| **Touchscreen** | Novatek NT36672A (SPI) | **Custom KMDF driver** in this repo (`touch/`) — protocol is known from the Linux `novatek-nvt-ts` driver | ✅ tractable (weeks) |
| **Wi-Fi (+BT)** | Qualcomm WCN3990 | **Integrate official Qualcomm drivers** — SD835 laptops (Asus NovaGo / HP Envy x2) shipped with the *same* WCN3990 chip; signed driver packages are archived by WOA-Project | ✅ tractable (days) |
| **Bluetooth** | WCN3990 BT | Same reference packages as Wi-Fi (`bluetooth/`) — vendor transport + firmware, inbox BT stack does profiles | ✅ tractable (days) |
| **Battery / charging** | PM6125 PMIC (SPMI) | Stage A: ACPI Control Method Battery via AML over SPMI (proven on j606f, same SoC); Stage B: custom KMDF charger/Type-C driver modeled on topaz's `TopazBattery` (`battery/`) | ✅ tractable (days→weeks) |
| **GPU** | Adreno 610 | Port topaz-woa's proven A610 stack: WDDM KMD (`TopazGpuW`→`LimeGpuW`) + Mesa freedreno/d3d10umd UMD + "GPU0" UEFI framebuffer handoff (`gpu/`) | ⚠️ big but proven (weeks–months) |
| **Audio** | WCD9375 codec + SoundWire | **Staged roadmap** (`audio/`) — Windows has no third-party SoundWire framework; validate PortCls first, then adapt Qualcomm audio stack | ⚠️ hard (months) |

> These are **experimental** drivers. Test on a device you can recover
> (unlocked bootloader, `fastboot boot`), enable test signing only on a
> dedicated Windows install, and expect blue screens while developing.

## Layout

```
drivers/
├── touch/NvtNt36672a/   Custom KMDF+VHF touchscreen driver (skeleton → implement)
├── wifi/                WCN3990 integration guide (official driver reuse)
├── bluetooth/           WCN3990 BT integration guide (same driver packages)
├── battery/             PM6125 battery/charging roadmap (+ ACPI CM battery)
├── gpu/                 Adreno 610 port plan (topaz-woa stack → LimeGpuW + Mesa)
├── audio/               WCD9375/SoundWire staged roadmap + PortCls test-tone plan
└── acpi/                SSDT samples the UEFI firmware must expose to Windows
```

Build/sign/test workflow lives in [`../docs/WINDOWS-DRIVERS.md`](../docs/WINDOWS-DRIVERS.md).

## Order of work (recommended)

1. **Wi-Fi first** — least code, biggest UX win. Extract the reference driver
   package, adapt the INF/ACPI IDs, install with `pnputil`.
2. **Battery + Bluetooth next** — ACPI CM battery for charge % (days), then
   the BT package from the same Qualcomm reference set.
3. **Touchscreen** — bring up with polling (no IRQ wiring needed),
   then switch to the GPIO interrupt. Needs the Qualcomm SPI (SPB) controller
   driver to be working first (same reference-driver source).
4. **GPU** — follow `gpu/README.md` (port topaz-woa's stages G1→G4).
5. **Audio last** — start with USB audio (inbox driver) for daily use; work the
   SoundWire problem in the background.

## Hardware facts we have

* **NT36672A** — Novatek NT36xxx family, firmware-in-flash (no boot-time
  download needed, unlike NT36536). Point data = **65-byte frames**, 10
  fingers, 6 bytes/finger (id/status, x, y, area, pressure). See
  `touch/NvtNt36672a/NvtProtocol.h` for the frame layout and references.
* **WCN3990** — 2×2 802.11ac + BT5 combo; used by Snapdragon 835/845-era
  devices with **working Windows drivers**.
* **WCD9375** — SoundWire (SWIM) codec behind the LPASS macro; no public
  Windows driver source exists for this codec.

## Prior art (read before writing code)

* [WOA-Project/Qualcomm-Reference-Drivers](https://github.com/WOA-Project/Qualcomm-Reference-Drivers) — signed reference drivers (SD835/850, SD8cx, SD7c) from Windows Update
* [WOA-Project/FakeTouch](https://github.com/WOA-Project/FakeTouch) — touch driver skeleton template
* [WOA-Project/STTouch](https://github.com/WOA-Project/STTouch) and [SynapticsTouch](https://github.com/1010at/SynapticsTouch) — real KMDF touch drivers (HID minidriver pattern)
* Linux [`novatek-nvt-ts.c`](https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git/tree/drivers/input/touchscreen/novatek-nvt-ts.c) + [NT36xxx patch series](https://lkml.iu.edu/hypermail/linux/kernel/2010.2/01334.html) — the protocol reference for the touch driver
* WDK samples: `msvad` (virtual audio), `vhf` (virtual HID), SPB client docs
