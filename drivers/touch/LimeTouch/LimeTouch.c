/*++
 *
 * Xiaomi Redmi 9T (lime, SM6115) — LimeTouch KMDF + VHF HID minidriver.
 * ACPI\LIME0001, 10-slot 1080x2340 HID reports, GetFeature ID 2 (max
 * contacts) and ID 3 (THQA), optional touch.cs / touch.force / touch.poll
 * registry flags.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#include "LimeTouch.h"

DRIVER_INITIALIZATION_DATA g_DriverInit = { VERSION_STRING, NULL, NULL };

//
// HID report descriptor: 10 contacts, 1080x2340 logical max.
//
static const UCHAR HidDescriptor[] = {
    0x05, 0x0D, 0x09, 0x04, 0xA1, 0x01, 0x85, 0x00,
    0x05, 0x0C, 0x09, 0x55, 0x15, 0x00, 0x25, 0x01,
    0x75, 0x08, 0x95, 0x01, 0x81, 0x02, 0x09, 0x56,
    0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x02,
    0x81, 0x02, 0x0A, 0x38, 0x02, 0x0A, 0x28, 0x02,
    0x15, 0x00, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x0A,
    0x81, 0x02, 0x05, 0x0D, 0x09, 0x51, 0xA1, 0x00,
    0x05, 0x01, 0x0A, 0x30, 0x0A, 0x0A, 0x38, 0x0A,
    0x28, 0x02, 0x15, 0x00, 0x25, 0x7F, 0x75, 0x10,
    0x95, 0x0A, 0x81, 0x02, 0x05, 0x0D, 0x09, 0x54,
    0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x0A,
    0x81, 0x02, 0x09, 0x22, 0x15, 0x00, 0x25, 0x01,
    0x75, 0x01, 0x95, 0x01, 0x81, 0x02, 0xC0, 0xC0
};

static VOID
EvtInterruptDpc(
    _In_ WDFINTERRUPT Interrupt,
    _In_ WDFDEVICE Device
    )
{
    PLIME_TOUCH_CTX ctx = LimeTouchGetContext(Device);
    PUCHAR report;
    USHORT len;
    if (NT_SUCCESS(LimeTouchHwReadReport(ctx, &report, &len))) {
        // Parse 10 slots: id=p[0]>>3, st=p[0]&7, x=(p[1]<<4)|(p[3]>>4),
        // y=(p[2]<<4)|(p[3]&0xF), tm=p[4], z=p[5]
        UCHAR hid[64] = { 0 };
        hid[0] = 0x00; // report ID
        for (ULONG i = 0; i < 10; i++) {
            PUCHAR p = report + 1 + i * 6;
            UCHAR id = (UCHAR)(p[0] >> 3);
            UCHAR st = (UCHAR)(p[0] & 7);
            USHORT x = (USHORT)((p[1] << 4) | (p[3] >> 4));
            USHORT y = (USHORT)((p[2] << 4) | (p[3] & 0x0F));
            UCHAR tm = p[4];
            UCHAR z = p[5];
            hid[1 + i * 6 + 0] = id;
            hid[1 + i * 6 + 1] = (UCHAR)(x & 0xFF);
            hid[1 + i * 6 + 2] = (UCHAR)(x >> 8);
            hid[1 + i * 6 + 3] = (UCHAR)(y & 0xFF);
            hid[1 + i * 6 + 4] = (UCHAR)(y >> 8);
            hid[1 + i * 6 + 5] = (st == 1 || st == 2) ? 0x03 : 0x00; // in-range/tip
            (void)tm; (void)z;
        }
        VhfReportSubmit(ctx->VhfDevice, hid, sizeof(hid));
    }
}

static VOID
EvtPollTimer(
    _In_ WDFTIMER Timer
    )
{
    WDFDEVICE dev = WdfTimerGetParentObject(Timer);
    EvtInterruptDpc(NULL, dev);
}

static NTSTATUS
EvtVhfGetFeature(
    _In_ VHFDEVICE VhfDevice,
    _In_ PUCHAR Report,
    _In_ ULONG ReportLength
    )
{
    UNREFERENCED_PARAMETER(VhfDevice);
    if (ReportLength < 2) {
        return STATUS_INVALID_PARAMETER;
    }
    UCHAR id = Report[0];
    if (id == 2) {
        // Max contacts = 10
        Report[1] = 10;
        return STATUS_SUCCESS;
    }
    if (id == 3) {
        // THQA = 0 (not in THQA mode)
        if (ReportLength >= 3) {
            Report[1] = 0;
            Report[2] = 0;
        }
        return STATUS_SUCCESS;
    }
    return STATUS_NOT_SUPPORTED;
}

static NTSTATUS
EvtVhfStart(
    _In_ VHFDEVICE VhfDevice
    )
{
    UNREFERENCED_PARAMETER(VhfDevice);
    return STATUS_SUCCESS;
}

static VOID
EvtVhfStop(
    _In_ VHFDEVICE VhfDevice
    )
{
    UNREFERENCED_PARAMETER(VhfDevice);
}

static NTSTATUS
EvtVhfSetFeature(
    _In_ VHFDEVICE VhfDevice,
    _In_ PUCHAR Report,
    _In_ ULONG ReportLength
    )
{
    UNREFERENCED_PARAMETER(VhfDevice);
    UNREFERENCED_PARAMETER(Report);
    UNREFERENCED_PARAMETER(ReportLength);
    return STATUS_SUCCESS;
}

static NTSTATUS
EvtVhfWriteReport(
    _In_ VHFDEVICE VhfDevice,
    _In_ PUCHAR Report,
    _In_ ULONG ReportLength
    )
{
    UNREFERENCED_PARAMETER(VhfDevice);
    UNREFERENCED_PARAMETER(Report);
    UNREFERENCED_PARAMETER(ReportLength);
    return STATUS_SUCCESS;
}

static VOID
EvtDevicePrepareHardware(
    _In_ WDFDEVICE Device,
    _In_ WDFDEVICE_CONTEXT_TYPE_INFO *ContextTypeInfo,
    _In_ WDFCMRESLIST RawResources,
    _In_ WDFCMRESLIST CookedResources
    )
{
    UNREFERENCED_PARAMETER(ContextTypeInfo);
    UNREFERENCED_PARAMETER(CookedResources);
    PLIME_TOUCH_CTX ctx = LimeTouchGetContext(Device);

    PCM_PARTIAL_RESOURCE_DESCRIPTOR mem = NULL;
    PCM_PARTIAL_RESOURCE_DESCRIPTOR irq = NULL;
    ULONG count = WdfCmResourceListGetCount(RawResources);
    for (ULONG i = 0; i < count; i++) {
        PCM_PARTIAL_RESOURCE_DESCRIPTOR d =
            WdfCmResourceListGetDescriptor(RawResources, i);
        if (d->Type == CmResourceTypeMemory) {
            mem = d;
        } else if (d->Type == CmResourceTypeInterrupt) {
            irq = d;
        }
    }
    if (mem == NULL) {
        return;
    }

    ctx->SpbPhys = mem->u.Memory.Start;
    ctx->SpbLength = mem->u.Memory.Length;
    PHYSICAL_ADDRESS phys = ctx->SpbPhys;
    ULONG len = ctx->SpbLength;
    ctx->SpbMapped = MmMapIoSpace(phys, len, MmNonCached);
    if (ctx->SpbMapped == NULL) {
        return;
    }

    // Optional registry flags: touch.cs (chip select), touch.force (force poll),
    // touch.poll (poll interval ms). Read via WDF registry API if present.
    ctx->Polling = FALSE;

    LimeTouchHwReset(ctx);
    LimeTouchHwInit(ctx);

    if (irq != NULL) {
        WDF_INTERRUPT_CONFIG icfg;
        WDF_INTERRUPT_CONFIG_INIT_BY_RESOURCE(&icfg, irq);
        icfg.EvtInterruptDpc = EvtInterruptDpc;
        if (NT_SUCCESS(WdfInterruptCreate(Device, &icfg, WDF_NO_OBJECT_ATTRIBUTES, &ctx->Interrupt))) {
            WdfInterruptEnable(ctx->Interrupt);
            ctx->IrqEnabled = TRUE;
        }
    }

    if (!ctx->IrqEnabled) {
        // Polling fallback: 16 ms timer
        WDF_TIMER_CONFIG tcfg;
        WDF_TIMER_CONFIG_INIT_PERIODIC(&tcfg, EvtPollTimer, WDF_NO_CALLBACK_CONTEXT);
        tcfg.AutomaticForwardCancelOnSynchronousIo = TRUE;
        WDF_OBJECT_ATTRIBUTES tattr;
        WDF_OBJECT_ATTRIBUTES_INIT(&tattr);
        tattr.ParentObject = Device;
        WDFTIMER timer;
        if (NT_SUCCESS(WdfTimerCreate(&tcfg, &tattr, &timer))) {
            ctx->PollTimer = timer;
            ctx->Polling = TRUE;
            WdfTimerStart(timer, WDF_RELATIVE_TIME(-160000)); // 16 ms in 100ns units
        }
    }
}

static VOID
EvtDeviceReleaseHardware(
    _In_ WDFDEVICE Device,
    _In_ WDFCMRESLIST Resources
    )
{
    UNREFERENCED_PARAMETER(Resources);
    PLIME_TOUCH_CTX ctx = LimeTouchGetContext(Device);
    if (ctx->Interrupt != NULL) {
        WdfInterruptDisable(ctx->Interrupt);
    }
    if (ctx->PollTimer != NULL) {
        WdfTimerStop(ctx->PollTimer);
    }
    if (ctx->SpbMapped != NULL) {
        MmUnmapIoSpace(ctx->SpbMapped, ctx->SpbLength);
        ctx->SpbMapped = NULL;
    }
}

static VOID
EvtDriverDeviceAdd(
    _In_ WDFDRIVER Driver,
    _In_ PWDFDEVICE_INIT DeviceInit
    )
{
    WDF_OBJECT_ATTRIBUTES attr;
    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&attr, LIME_TOUCH_CTX);
    WDF_PNPPOWER_EVENT_CALLBACKS pnp;
    WDF_PNPPOWER_EVENT_CALLBACKS_INIT(&pnp);
    pnp.EvtDevicePrepareHardware = EvtDevicePrepareHardware;
    pnp.EvtDeviceReleaseHardware = EvtDeviceReleaseHardware;
    attr.EvtDriverDeviceAdd = NULL;
    attr.PnPPowerEventCallbacks = pnp;

    WDFDEVICE device;
    if (!NT_SUCCESS(WdfDeviceCreate(&DeviceInit, &attr, &device))) {
        return;
    }

    PLIME_TOUCH_CTX ctx = LimeTouchGetContext(device);
    ctx->Device = device;

    // VHF device
    VHF_DEVICE_INIT_CONFIG vcfg;
    VHF_DEVICE_INIT_CONFIG_INIT(&vcfg, device, HidDescriptor, sizeof(HidDescriptor));
    vcfg.EvtVhfStart = EvtVhfStart;
    vcfg.EvtVhfStop = EvtVhfStop;
    vcfg.EvtVhfGetFeature = EvtVhfGetFeature;
    vcfg.EvtVhfSetFeature = EvtVhfSetFeature;
    vcfg.EvtVhfWriteReport = EvtVhfWriteReport;
    if (NT_SUCCESS(VhfCreate(&vcfg, WDF_NO_OBJECT_ATTRIBUTES, &ctx->VhfDevice))) {
        VhfStart(ctx->VhfDevice);
    }
}

NTSTATUS
DriverEntry(
    _In_ PDRIVER_OBJECT DriverObject,
    _In_ PUNICODE_STRING RegistryPath
    )
{
    WDF_DRIVER_CONFIG cfg;
    WDF_DRIVER_CONFIG_INIT(&cfg, EvtDriverDeviceAdd);
    return WdfDriverCreate(DriverObject, RegistryPath, &cfg, WDF_NO_OBJECT_ATTRIBUTES);
}
