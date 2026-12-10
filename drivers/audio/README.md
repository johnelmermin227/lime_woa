# Audio (WCD9375 + SoundWire) — roadmap

The hardest of the three. Windows on ARM has **no third-party SoundWire
framework**: on official devices the whole audio path (LPASS/SoundWire bus
master + codec + WaveRT miniport) is one Qualcomm stack. The WCD9375 codec is
driven over Qualcomm's SWIM (SoundWire) — there is no inbox driver and no
public source.

## Staged plan

### Stage 0 — interim: USB audio (works today)
Use any USB-C audio dongle — the inbox USB audio class driver works on ARM64.
This gets you usable sound while Stages 1–3 progress.

### Stage 1 — prove the Windows audio stack (this folder, `TestTone/`)
A minimal **PortCls WaveRT miniport** that renders a test tone/silence with a
simulated DMA buffer. Goal: prove that a kernel audio driver loads and the
Windows audio engine runs on `lime` (ARM64, our ACPI). Nothing hardware-
specific yet. Base it on the WDK **`msvad`** sample (virtual audio device) —
that sample is exactly this skeleton, maintained and buildable.

### Stage 2 — survey Qualcomm reference stacks
The reference-driver repo (`Qualcomm-Reference-Drivers`, folders
`7280_WINDOWS_CLS`, `8480_CRD`) contains Qualcomm ACP/SoundWire audio driver
sets for SD7c/SD8cx-class platforms. Research task: inventory them and find
which pieces are reusable for WCD9375:

| Piece | Question |
|---|---|
| Audio bus driver (ACP/SWIM master) | Is it SoC-specific or generic across recent parts? |
| Codec driver | Which codecs are covered (WCD9385? 9370?) — is 9375 close enough to patch? |
| Miniport/effects | DSP topology, mic/speaker routing |

Realistic outcome: the bus driver may work with ACPI adaptation; the codec
driver will likely need a binary-patch or an interface shim to speak SWIM for
the 9375's register map. Expect reverse engineering.

### Stage 3 — WCD9375 bring-up
If Stage 2's codec driver is a dead end: write a codec driver against the
SWIM bus driver from Stage 2 (register map partly documented in Linux
`wcd9375.c`/`wcd937x.c` — SoundWire register transactions map 1:1 to the
codec's internal registers). Mic path + speaker amp (likely WSA881x on
SoundWire too) are separate devices.

## Files here

| File | Purpose |
|---|---|
| `TestTone/` | Stage-1 PortCls skeleton (driver + adapter + WaveRT stub) |
| `README.md` | this roadmap |

The `TestTone` skeleton is intentionally incomplete (marked `TODO`) — copy the
working `msvad` sample next to it and diff; the skeleton only shows how to
structure the adapter/miniport split for our repo.

## ACPI side

See [`../acpi/ssdt-audio.asl`](../acpi/ssdt-audio.asl) — Windows audio drivers
match on ACPI nodes (codec HID + SoundWire controller + speaker amp). The UEFI
firmware (Silicium-ACPI) must expose these before any driver will bind.
