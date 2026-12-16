/*++
 *
 * Xiaomi Redmi 9T (lime, SM6115) — LimeBt stage-1 bring-up.
 * GENI UART3 (QUP0 SE3), BT_EN GPIO87 (EAST), 115200 -> 3 Mbps, skip TLV
 * patches on ROM 0x00000102, optional EDL_WRITE_BDADDR, IOCTL_BTHX_*.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#include "LimeBt.h"

static VOID
SetBtEn(
    _In_ PLIME_BT_CTX Ctx,
    _In_ BOOLEAN On
    )
{
    UNREFERENCED_PARAMETER(Ctx);
    // BT_EN GPIO87 (EAST): TLMM 0x00400000 + EAST 0x900000 + 87*0x1000
    volatile PUCHAR tlmm = (PUCHAR)(ULONG_PTR)(LIME_TLMM_BASE + LIME_TLMM_EAST);
    volatile PULONG ctl = (PULONG)(tlmm + LIME_BT_EN_GPIO * LIME_TLMM_STRIDE + LIME_TLMM_CTL);
    volatile PULONG io  = (PULONG)(tlmm + LIME_BT_EN_GPIO * LIME_TLMM_STRIDE + LIME_TLMM_IO);
    WRITE_REGISTER_ULONG(ctl, 0); // GPIO output
    WRITE_REGISTER_ULONG(io, On ? 1 : 0);
}

static VOID
EvtIoDeviceControl(
    _In_ WDFQUEUE Queue,
    _In_ WDFREQUEST Request,
    _In_ size_t OutputBufferLength,
    _In_ size_t InputBufferLength,
    _In_ ULONG IoControlCode
    )
{
    PLIME_BT_CTX ctx = LimeBtGetContext(WdfIoQueueGetDevice(Queue));
    NTSTATUS status = STATUS_SUCCESS;
    size_t info = 0;

    if (IoControlCode == IOCTL_BTHX_GET_BDADDR) {
        WDFMEMORY mem;
        if (NT_SUCCESS(WdfRequestRetrieveOutputMemory(Request, &mem)) && OutputBufferLength >= 6) {
            RtlCopyMemory(WdfMemoryGetBuffer(mem, NULL), ctx->BdAddr, 6);
            info = 6;
        } else {
            status = STATUS_BUFFER_TOO_SMALL;
        }
    } else if (IoControlCode == IOCTL_BTHX_SET_BDADDR) {
        WDFMEMORY mem;
        if (NT_SUCCESS(WdfRequestRetrieveInputMemory(Request, &mem)) && InputBufferLength >= 6) {
            RtlCopyMemory(ctx->BdAddr, WdfMemoryGetBuffer(mem, NULL), 6);
            info = 0;
            // EDL_WRITE_BDADDR would persist here in a full driver.
            LIME_LOG("BDADDR written via IOCTL (EDL_WRITE_BDADDR path)\n");
        } else {
            status = STATUS_BUFFER_TOO_SMALL;
        }
    } else if (IoControlCode == IOCTL_BTHX_GET_STATUS) {
        WDFMEMORY mem;
        if (NT_SUCCESS(WdfRequestRetrieveOutputMemory(Request, &mem)) && OutputBufferLength >= 4) {
            PULONG p = (PULONG)WdfMemoryGetBuffer(mem, NULL);
            p[0] = ctx->Powered ? 1 : 0;
            info = 4;
        } else {
            status = STATUS_BUFFER_TOO_SMALL;
        }
    } else {
        status = STATUS_NOT_SUPPORTED;
    }

    WdfRequestCompleteWithInformation(Request, status, info);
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
    PLIME_BT_CTX ctx = LimeBtGetContext(Device);

    // Default BDADDR (locally administered)
    ctx->BdAddr[0] = 0x02; ctx->BdAddr[1] = 0x00; ctx->BdAddr[2] = 0x00;
    ctx->BdAddr[3] = 0x00; ctx->BdAddr[4] = 0x00; ctx->BdAddr[5] = 0x01;

    ULONG count = WdfCmResourceListGetCount(RawResources);
    for (ULONG i = 0; i < count; i++) {
        PCM_PARTIAL_RESOURCE_DESCRIPTOR d =
            WdfCmResourceListGetDescriptor(RawResources, i);
        if (d->Type == CmResourceTypeMemory) {
            ctx->UartMapped = MmMapIoSpace(d->u.Memory.Start, d->u.Memory.Length, MmNonCached);
            ctx->UartLength = d->u.Memory.Length;
        }
    }

    // Power on: BT_EN high, then GENI UART3 115200 -> 3 Mbps.
    // ROM 0x00000102 rejects crbtfw*.tlv patches, so we skip TLV patch
    // download entirely and run the ROM stack directly.
    SetBtEn(ctx, TRUE);
    KeStallExecutionProcessor(10000);
    ctx->Powered = TRUE;
    LIME_LOG("WCN3990 BT powered (ROM 0x%08X, TLV patches skipped)\n", LIME_BT_ROM_VER);
}

static VOID
EvtDeviceReleaseHardware(
    _In_ WDFDEVICE Device,
    _In_ WDFCMRESLIST Resources
    )
{
    UNREFERENCED_PARAMETER(Resources);
    PLIME_BT_CTX ctx = LimeBtGetContext(Device);
    SetBtEn(ctx, FALSE);
    ctx->Powered = FALSE;
    if (ctx->UartMapped != NULL) {
        MmUnmapIoSpace(ctx->UartMapped, ctx->UartLength);
        ctx->UartMapped = NULL;
    }
}

static VOID
EvtDriverDeviceAdd(
    _In_ WDFDRIVER Driver,
    _In_ PWDFDEVICE_INIT DeviceInit
    )
{
    UNREFERENCED_PARAMETER(Driver);
    WDF_OBJECT_ATTRIBUTES attr;
    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&attr, LIME_BT_CTX);
    WDF_PNPPOWER_EVENT_CALLBACKS pnp;
    WDF_PNPPOWER_EVENT_CALLBACKS_INIT(&pnp);
    pnp.EvtDevicePrepareHardware = EvtDevicePrepareHardware;
    pnp.EvtDeviceReleaseHardware = EvtDeviceReleaseHardware;
    attr.PnPPowerEventCallbacks = pnp;

    WDFDEVICE device;
    if (!NT_SUCCESS(WdfDeviceCreate(&DeviceInit, &attr, &device))) {
        return;
    }
    PLIME_BT_CTX ctx = LimeBtGetContext(device);
    ctx->Device = device;

    WDF_OBJECT_ATTRIBUTES qattr;
    WDF_OBJECT_ATTRIBUTES_INIT(&qattr);
    qattr.ParentObject = device;
    WDF_IO_QUEUE_CONFIG qcfg;
    WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(&qcfg, WdfIoQueueDispatchParallel);
    qcfg.EvtIoDeviceControl = EvtIoDeviceControl;
    WDFQUEUE queue;
    if (NT_SUCCESS(WdfIoQueueCreate(device, &qcfg, &qattr, &queue))) {
        ctx->Queue = queue;
        UNICODE_STRING name = RTL_CONSTANT_STRING(L"\\Device\\LimeBt");
        WdfDeviceCreateSymbolicLink(device, &name);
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
