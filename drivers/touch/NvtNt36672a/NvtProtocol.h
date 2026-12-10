/*++
  NvtProtocol.h — Novatek NT36xxx (incl. NT36672A) touch report protocol.

  Protocol facts taken from the Linux drivers:
    * mainline drivers/input/touchscreen/novatek-nvt-ts.c (NT11205, NT36672A)
    * the NT36xxx patch series (NT36525/36672A/36676F/36772/36870):
      https://lkml.iu.edu/hypermail/linux/kernel/2010.2/01334.html

  Frame layout (POINT_DATA_LEN = 65 bytes), one IRQ = one frame:
    byte 0        : frame marker (0x5A when valid, 0x00 otherwise — verify)
    byte 1..60    : 10 fingers x 6 bytes each (see NVT_FINGER_RAW)
    byte 63, 64   : high bytes of pressure for fingers 0 and 1

  Finger i (offset ppos = 6*i into the finger area):
    +0 : [7:3] contact id (1..10), [2:0] status (0x01 = down, else up)
    +1 : x [11:4]
    +2 : x [3:0] << 4 | y [11:8]      <-- verify! see NVT_XY_LAYOUT below
    +3 : y [7:0]
    +4 : contact area
    +5 : pressure (low byte)

  NOTE: the exact x/y nibble packing differs between NT36xxx generations.
  The parser below uses the layout from the patch-series code; if coordinates
  come out garbled on real hardware, capture one raw frame (SPI sniffer or a
  debug read in NvtSpbReadFrame) and adjust NVT_XY_LAYOUT. Cross-check
  against novatek-nvt-ts.c and the downstream nt36xxx.c used by Xiaomi.

  SPI transport: address + 1 dummy byte, then data, single message
  (per the NT36536 SPI glue discussion; confirm for NT36672A).
  The point-report "address" on this family is read via a plain frame read
  (no address phase) on some firmwares — verify on hardware.

  NT36672A has firmware in flash: NO boot-time firmware download is needed
  (unlike NT36536 "no-flash" parts).
--*/

#pragma once

#include "NvtNt36672a.h"

#define NVT_POINT_DATA_LEN   65
#define NVT_MAX_FINGERS      10
#define NVT_FINGER_AREA_OFF   1   // frame offset of finger[0] (after marker)

#define NVT_FRAME_MARKER_VALID 0x5A

// Global register pages (from the NT36xxx patch series)
#define NVT_PAGE_CHIP_INFO     0x0001F64E
#define NVT_PAGE_FIRM_INFO     0x0001F880   // TODO: verify against nt36xxx source

// Chip info: read chip id for a sanity check at start-up.
NTSTATUS
NvtReadChipInfo(
    _In_  PNVT_DEVICE_CONTEXT Ctx,
    _Out_writes_(6) PUCHAR    ChipId
    );

// Read one 65-byte point frame over SPB/SPI.
NTSTATUS
NvtSpbReadFrame(
    _In_  PNVT_DEVICE_CONTEXT           Ctx,
    _Out_writes_(NVT_POINT_DATA_LEN) PUCHAR Frame
    );

// Parse a raw frame into finger slots. Returns number of fingers down.
UINT8
NvtParsePointData(
    _In_reads_(NVT_POINT_DATA_LEN) const UCHAR* Frame,
    _Out_writes_(NVT_MAX_FINGERS) NVT_FINGER   Fingers
    );

// Push parsed fingers into the HID stack via VHF.
VOID
NvtSubmitHidReport(
    _In_ PNVT_DEVICE_CONTEXT Ctx,
    _In_reads_(NVT_MAX_FINGERS) const NVT_FINGER* Fingers,
    _In_ UINT8 ContactCount
    );

// VHF attach/detach (Driver.c)
NTSTATUS NvtVhfStart(_In_ PNVT_DEVICE_CONTEXT Ctx);
VOID     NvtVhfStop (_In_ PNVT_DEVICE_CONTEXT Ctx);
