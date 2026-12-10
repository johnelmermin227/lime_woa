/*++
  Driver.c — KMDF entry points for the NT36672A touch driver (experimental).

  Bring-up strategy:
    1. Polling mode (default): a WDF timer reads a frame every 16 ms and feeds
       HID reports. Works before any IRQ wiring exists — use this first.
    2. IRQ mode: GPIO interrupt from the touch controller queues a work item
       that reads exactly one frame per interrupt (like the Linux driver).

  Required before this loads:
    * ACPI node with the SPI connection + IRQ/reset GPIOs (see ../../acpi)
    * a working Qualcomm SPI (SPB) controller driver
--*/

#include <ntddk.h>
#include <wdf.h>
#include <vhf.h>
#include "NvtNt36672a.h"
#include "NvtProtocol.h"
#include "HidDescriptor.h"

DRIVER_INITIALIZE DriverEntry;

EVT_WDF_DRIVER_DEVICE_ADD        NvtEvtDeviceAdd;
EVT_WDF_DEVICE_PREPARE_HARDWARE  NvtEvtPrepareHardware;
EVT_WDF_DEVICE_RELEASE_HARDWARE  NvtEvtReleaseHardware;
EVT_WDF_WORK_ITEM                NvtEvtReadWorkItem;
EVT_WDF_TIMER                    NvtEvtPollTimer;
EVT_WDF_INTERRUPT_ISR            NvtEvtInterruptIsr;

VOID NvtVhfSubmitReport(_In_ PNVT_DEVICE_CONTEXT Ctx, _In_ PHID_REPORT Report);

#ifdef ALLOC_PRAGMA
#pragma alloc_text(INIT, DriverEntry)
#endif

NTSTATUS
DriverEntry(
    _In_ PDRIVER_OBJECT  DriverObject,
    _In_ PUNICODE_STRING RegistryPath
    )
{
    WDF_DRIVER_CONFIG config;
    NTSTATUS status;

    WDF_DRIVER_CONFIG_INIT(&config, NvtEvtDeviceAdd);
    status = WdfDriverCreate(DriverObject, RegistryPath,
                             WDF_NO_OBJECT_ATTRIBUTES, &config, WDF_NO_HANDLE);
    return status;
}

NTSTATUS
NvtEvtDeviceAdd(
    _In_    WDFDRIVER       Driver,
    _Inout_ PWDFDEVICE_INIT DeviceInit
    )
{
    WDF_OBJECT_ATTRIBUTES attrs;
    WDFDEVICE device;
    PNVT_DEVICE_CONTEXT ctx;
    NTSTATUS status;

    UNREFERENCED_PARAMETER(Driver);

    WdfDeviceInitSetDeviceType(DeviceInit, FILE_DEVICE_UNKNOWN);
    WdfDeviceInitSetExclusive(DeviceInit, FALSE);

    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&attrs, NVT_DEVICE_CONTEXT);
    status = WdfDeviceCreate(&DeviceInit, &attrs, &device);
    if (!NT_SUCCESS(status)) { return status; }

    ctx = NvtGetContext(device);
    RtlZeroMemory(ctx, sizeof(*ctx));
    ctx->WdfDevice  = device;
    ctx->MaxX       = 1079;   // logical coordinates for HID
    ctx->MaxY       = 2339;
    ctx->UsePolling = TRUE;   // bring-up default; flip when IRQ is verified

    // Device interface for upper-layer diagnostics (optional).
    // TODO: WdfDeviceCreateDeviceInterface with a private GUID.

    status = NvtVhfStart(ctx);
    if (!NT_SUCCESS(status)) { return status; }

    return STATUS_SUCCESS;
}

NTSTATUS
NvtEvtPrepareHardware(
    _In_ WDFDEVICE    Device,
    _In_ WDFCMRESLIST ResourcesRaw,
    _In_ WDFCMRESLIST ResourcesTranslated
    )
{
    PNVT_DEVICE_CONTEXT ctx = NvtGetContext(Device);

    UNREFERENCED_PARAMETER(ResourcesRaw);

    // 1. Open the SPB (SPI) target.
    //    TODO: open the SPB connection target for this device (WDK:
    //    "Opening an SPB target"), store in ctx->SpbTarget. The connection
    //    comes from the ACPI SerialBus resource in ResourcesTranslated.

    // 2. Chip sanity check.
    //    TODO: NvtReadChipInfo() — abort prepare if id doesn't match
    //    NT36672A (or the family), so we never talk to a wrong panel.

    // 3. Start polling or enable the interrupt.
    {
        WDF_TIMER_CONFIG timerConfig;
        WDF_OBJECT_ATTRIBUTES timerAttrs;

        WDF_TIMER_CONFIG_INIT_PERIODIC(&timerConfig, NvtEvtPollTimer, 16);
        WDF_OBJECT_ATTRIBUTES_INIT(&timerAttrs);
        timerAttrs.ParentObject = Device;
        (void)WdfTimerCreate(&timerConfig, &timerAttrs, &ctx->PollTimer);
        if (ctx->PollTimer) { WdfTimerStart(ctx->PollTimer, WDF_REL_TIMEOUT_IN_MS(16)); }
    }

    // TODO(IRQ mode): register EvtInterruptIsr + Dpc for the GPIO interrupt
    // resource, set ctx->UsePolling = FALSE, stop the timer.

    return STATUS_SUCCESS;
}

NTSTATUS
NvtEvtReleaseHardware(
    _In_ WDFDEVICE    Device,
    _In_ WDFCMRESLIST ResourcesTranslated
    )
{
    PNVT_DEVICE_CONTEXT ctx = NvtGetContext(Device);

    UNREFERENCED_PARAMETER(ResourcesTranslated);

    if (ctx->PollTimer)  { WdfTimerStop(ctx->PollTimer, TRUE); }
    NvtVhfStop(ctx);

    // TODO: close ctx->SpbTarget when wired up.
    return STATUS_SUCCESS;
}

// Shared "read one frame and report" path (timer + IRQ both use this).
static VOID
NvtReadAndReport(
    _In_ PNVT_DEVICE_CONTEXT Ctx
    )
{
    UCHAR    frame[NVT_POINT_DATA_LEN];
    NVT_FINGER fingers[NVT_MAX_FINGERS];
    UINT8    count;

    if (!NT_SUCCESS(NvtSpbReadFrame(Ctx, frame))) { return; }

    count = NvtParsePointData(frame, fingers);
    NvtSubmitHidReport(Ctx, fingers, count);
}

VOID
NvtEvtPollTimer(_In_ WDFTIMER Timer)
{
    PNVT_DEVICE_CONTEXT ctx = NvtGetContext(WdfTimerGetParentObject(Timer));
    NvtReadAndReport(ctx);
}

VOID
NvtEvtReadWorkItem(_In_ WDFWORKITEM WorkItem)
{
    PNVT_DEVICE_CONTEXT ctx =
        NvtGetContext(WdfWorkItemGetParentObject(WorkItem));
    NvtReadAndReport(ctx);
}

BOOLEAN
NvtEvtInterruptIsr(
    _In_ WDFINTERRUPT Interrupt,
    _In_ ULONG        MessageID
    )
{
    PNVT_DEVICE_CONTEXT ctx = NvtGetContext(WdfInterruptGetDevice(Interrupt));

    UNREFERENCED_PARAMETER(MessageID);

    if (ctx->ReadWorkItem) {
        WdfWorkItemEnqueue(ctx->ReadWorkItem);
    }
    return TRUE;
}

// ---------------------------------------------------------------------------
// VHF glue — creates the virtual HID device Windows binds hidclass to.
// ---------------------------------------------------------------------------
NTSTATUS
NvtVhfStart(_In_ PNVT_DEVICE_CONTEXT Ctx)
{
    VHF_CONFIG vhfConfig;
    NTSTATUS   status;

    VHF_CONFIG_INIT(&vhfConfig,
                    WdfDeviceWdmGetDeviceObject(Ctx->WdfDevice),
                    sizeof(NvtHidReportDescriptor),
                    (PHID_REPORT_DESCRIPTOR)NvtHidReportDescriptor);

    vhfConfig.VhfClientContext = Ctx;
    // TODO: set vhfConfig.EvtVhfCleanup / vendor requests if needed.

    status = VhfCreate(&vhfConfig, &Ctx->VhfHandle);
    if (NT_SUCCESS(status)) {
        VhfStart(Ctx->VhfHandle);
    }
    return status;
}

VOID
NvtVhfStop(_In_ PNVT_DEVICE_CONTEXT Ctx)
{
    if (Ctx->VhfHandle) {
        VhfDelete(Ctx->VhfHandle, TRUE);
        Ctx->VhfHandle = NULL;
    }
}

VOID
NvtVhfSubmitReport(
    _In_ PNVT_DEVICE_CONTEXT Ctx,
    _In_ PHID_REPORT         Report
    )
{
    HID_XFER_PACKET packet;

    if (!Ctx->VhfHandle) { return; }

    RtlZeroMemory(&packet, sizeof(packet));
    packet.reportBuffer     = &Report->ReportId;   // id + payload
    packet.reportBufferLen  = 1 + Report->ReportBufferLength;
    packet.reportId         = Report->ReportId;

    VhfReadReportSubmit(Ctx->VhfHandle, &packet);
}
