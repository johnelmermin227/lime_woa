/*++
  NvtProtocol.c — frame parser + HID report builder for NT36xxx touch data.
--*/

#include "NvtProtocol.h"
#include "HidDescriptor.h"

#pragma warning(disable: 4100) // TODO: remove as stubs get filled in

UINT8
NvtParsePointData(
    _In_reads_(NVT_POINT_DATA_LEN) const UCHAR* Frame,
    _Out_writes_(NVT_MAX_FINGERS) NVT_FINGER   Fingers
    )
{
    UINT8 count = 0;

    RtlZeroMemory(Fingers, sizeof(NVT_FINGER) * NVT_MAX_FINGERS);

    // Marker check — some firmwares don't use one; treat all-zero as "no data".
    if (Frame[0] != NVT_FRAME_MARKER_VALID) {
        for (UINT8 i = 1; i < NVT_POINT_DATA_LEN; i++) {
            if (Frame[i] != 0) { break; }
            if (i == NVT_POINT_DATA_LEN - 1) { return 0; }
        }
    }

    for (UINT8 i = 0; i < NVT_MAX_FINGERS; i++) {
        const UCHAR* p = &Frame[NVT_FINGER_AREA_OFF + 6 * i];
        UINT8  id     = p[0] >> 3;
        UINT8  status = p[0] & 0x07;
        UINT16 x, y;

        // NVT_XY_LAYOUT — verify on hardware (see NvtProtocol.h).
        x = (UINT16)(((p[1] & 0x0F) << 8) | p[2]);
        y = (UINT16)(((p[2] & 0xF0) << 4) | p[3]);

        if (id == 0 || id > NVT_MAX_FINGERS) { continue; }

        Fingers[i].Id       = id;
        Fingers[i].Down     = (status == 0x01) ? TRUE : FALSE;   // TODO: 0x02/0x03?
        Fingers[i].X        = x;
        Fingers[i].Y        = y;
        Fingers[i].Area     = p[4];
        Fingers[i].Pressure = p[5];
        if (i < 2) {
            Fingers[i].Pressure |= (UCHAR)(Frame[63 + i] << 8);   // hi byte
        }

        if (Fingers[i].Down) { count++; }
    }

    return count;
}

VOID
NvtSubmitHidReport(
    _In_ PNVT_DEVICE_CONTEXT Ctx,
    _In_reads_(NVT_MAX_FINGERS) const NVT_FINGER* Fingers,
    _In_ UINT8 ContactCount
    )
{
    HID_REPORT report;
    ULONG      offset = 0;

    RtlZeroMemory(&report, sizeof(report));

    // Report layout must match HidDescriptor.h exactly.
    report.ReportId = NVT_HID_REPORT_ID;

    // 10 contact slots, 5 bytes each: {id:4, tip:1, pad:3} x:2 y:2
    for (UINT8 i = 0; i < NVT_MAX_FINGERS; i++) {
        UCHAR  slot = (UCHAR)((Fingers[i].Id & 0x0F) << 1) |
                      (Fingers[i].Down ? 0x01 : 0x00);
        UINT16 x    = (Fingers[i].Down) ? Fingers[i].X : 0;
        UINT16 y    = (Fingers[i].Down) ? Fingers[i].Y : 0;

        report.Buffer[offset++] = slot;
        report.Buffer[offset++] = (UCHAR)(x & 0xFF);
        report.Buffer[offset++] = (UCHAR)(x >> 8);
        report.Buffer[offset++] = (UCHAR)(y & 0xFF);
        report.Buffer[offset++] = (UCHAR)(y >> 8);
    }

    report.Buffer[offset++] = ContactCount;
    report.Buffer[offset++] = 0;   // ScanTime low  (TODO: 1ms counter)
    report.Buffer[offset++] = 0;   // ScanTime high

    report.ReportBufferLength = offset;

    NvtVhfSubmitReport(Ctx, &report);   // TODO: implement in Driver.c
}

NTSTATUS
NvtReadChipInfo(
    _In_  PNVT_DEVICE_CONTEXT Ctx,
    _Out_writes_(6) PUCHAR    ChipId
    )
{
    // TODO: SPB read of NVT_PAGE_CHIP_INFO (0x0001F64E), 6-byte id.
    // Sequence per nt36xxx: switch page, read id bytes, restore page.
    UNREFERENCED_PARAMETER(Ctx);
    RtlZeroMemory(ChipId, 6);
    return STATUS_NOT_IMPLEMENTED;
}

NTSTATUS
NvtSpbReadFrame(
    _In_  PNVT_DEVICE_CONTEXT           Ctx,
    _Out_writes_(NVT_POINT_DATA_LEN) PUCHAR Frame
    )
{
    // TODO: issue the SPI frame read on Ctx->SpbTarget.
    //
    // With the SPB framework this is one read request of
    // NVT_POINT_DATA_LEN bytes (plus the family's dummy/address bytes —
    // verify on hardware). Use WDF request formatting for SPB I/O
    // (see WDK docs "Sending I/O to an SPB target" / IOCTL_SPB_*).
    //
    // Until that is wired up, return fake "no touch" frames so the HID
    // pipeline can be tested end-to-end.
    UNREFERENCED_PARAMETER(Ctx);
    RtlZeroMemory(Frame, NVT_POINT_DATA_LEN);
    return STATUS_SUCCESS;
}
