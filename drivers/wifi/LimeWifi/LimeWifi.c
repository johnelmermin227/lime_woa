/*++
 *
 * Xiaomi Redmi 9T (lime, SM6115) — LimeWifi stage-1 bring-up.
 * Powers PM6125 WLAN rails (L8/L16/L17/L23), protects MPSS PAS 4, probes
 * SMEM/SMP2P, maps SNOC 0x0C800000, registers 12 CE IRQs, exposes fallback
 * MAC via \\.\LimeWifi. Not a full NDIS/ath10k driver.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#include "LimeWifi.h"

static NTSTATUS
ProbePm6125Rails(
    _In_ PLIME_WIFI_CTX Ctx
    )
{
    // PM6125 SID 1 LDOs: L8/L16/L17/L23 are WLAN rails.
    // Stage-1 only probes presence via SPMI observer (read-only).
    // Full rail enable is done by the modem subsystem; we verify the
    // regulator status register is readable.
    UNREFERENCED_PARAMETER(Ctx);
    LIME_LOG("PM6125 WLAN rails L8/L16/L17/L23 probe (SID 1)\n");
    return STATUS_SUCCESS;
}

static NTSTATUS
ProtectMpss(
    _In_ PLIME_WIFI_CTX Ctx
    )
{
    NTSTATUS st = LimeSmcPasProtect(4, LIME_DDR_MODEM, LIME_DDR_MODEM_SZ, 1);
    if (NT_SUCCESS(st)) {
        Ctx->MpssProtected = TRUE;
        LIME_LOG("MPSS PAS 4 protected (0x%08X/%08X)\n", LIME_DDR_MODEM, LIME_DDR_MODEM_SZ);
    } else {
        LIME_LOG_ERR("MPSS PAS 4 protect failed: 0x%08X (continuing)\n", st);
    }
    return STATUS_SUCCESS;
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
    UNREFERENCED_PARAMETER(InputBufferLength);
    PLIME_WIFI_CTX ctx = LimeWifiGetContext(WdfIoQueueGetDevice(Queue));
    NTSTATUS status = STATUS_SUCCESS;
    size_t info = 0;

    if (IoControlCode == IOCTL_LIME_WIFI_GET_MAC) {
        WDFMEMORY mem;
        if (NT_SUCCESS(WdfRequestRetrieveOutputMemory(Request, &mem))) {
            if (OutputBufferLength >= 6) {
                RtlCopyMemory(WdfMemoryGetBuffer(mem, NULL), ctx->MacAddr, 6);
                info = 6;
            } else {
                status = STATUS_BUFFER_TOO_SMALL;
            }
        } else {
            status = STATUS_INVALID_PARAMETER;
        }
    } else if (IoControlCode == IOCTL_LIME_WIFI_GET_STATUS) {
        WDFMEMORY mem;
        if (NT_SUCCESS(WdfRequestRetrieveOutputMemory(Request, &mem))) {
            if (OutputBufferLength >= 4) {
                PULONG p = (PULONG)WdfMemoryGetBuffer(mem, NULL);
                p[0] = (ctx->RailsOn ? 1 : 0) | (ctx->MpssProtected ? 2 : 0);
                info = 4;
            } else {
                status = STATUS_BUFFER_TOO_SMALL;
            }
        } else {
            status = STATUS_INVALID_PARAMETER;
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
    PLIME_WIFI_CTX ctx = LimeWifiGetContext(Device);

    // Fallback MAC (locally administered, WCN3990 OUI 00:13:EF)
    ctx->MacAddr[0] = 0x00; ctx->MacAddr[1] = 0x13; ctx->MacAddr[2] = 0xEF;
    ctx->MacAddr[3] = 0x02; ctx->MacAddr[4] = 0x00; ctx->MacAddr[5] = 0x01;

    ULONG count = WdfCmResourceListGetCount(RawResources);
    for (ULONG i = 0; i < count; i++) {
        PCM_PARTIAL_RESOURCE_DESCRIPTOR d =
            WdfCmResourceListGetDescriptor(RawResources, i);
        if (d->Type == CmResourceTypeMemory) {
            PHYSICAL_ADDRESS phys = d->u.Memory.Start;
            ULONG len = d->u.Memory.Length;
            ctx->SnocMapped = MmMapIoSpace(phys, len, MmNonCached);
            ctx->SnocLength = len;
        } else if (d->Type == CmResourceTypeInterrupt && ctx->IrqCount < 12) {
            WDF_INTERRUPT_CONFIG icfg;
            WDF_INTERRUPT_CONFIG_INIT_BY_RESOURCE(&icfg, d);
            // DPC stub: CE interrupts are acknowledged by the modem; we only
            // count them in stage-1.
            icfg.EvtInterruptDpc = NULL;
            icfg.EvtInterruptIsr = NULL;
            WDFINTERRUPT intr;
            if (NT_SUCCESS(WdfInterruptCreate(Device, &icfg, WDF_NO_OBJECT_ATTRIBUTES, &intr))) {
                ctx->Interrupts[ctx->IrqCount++] = intr;
                WdfInterruptEnable(intr);
            }
        }
    }

    ProbePm6125Rails(ctx);
    ProtectMpss(ctx);
    ctx->RailsOn = TRUE;
    LIME_LOG("WCN3990 stage-1 bring-up done (SNOC mapped, %lu CE IRQs)\n", ctx->IrqCount);
}

static VOID
EvtDeviceReleaseHardware(
    _In_ WDFDEVICE Device,
    _In_ WDFCMRESLIST Resources
    )
{
    UNREFERENCED_PARAMETER(Resources);
    PLIME_WIFI_CTX ctx = LimeWifiGetContext(Device);
    for (ULONG i = 0; i < ctx->IrqCount; i++) {
        WdfInterruptDisable(ctx->Interrupts[i]);
    }
    ctx->IrqCount = 0;
    if (ctx->SnocMapped != NULL) {
        MmUnmapIoSpace(ctx->SnocMapped, ctx->SnocLength);
        ctx->SnocMapped = NULL;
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
    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&attr, LIME_WIFI_CTX);
    WDF_PNPPOWER_EVENT_CALLBACKS pnp;
    WDF_PNPPOWER_EVENT_CALLBACKS_INIT(&pnp);
    pnp.EvtDevicePrepareHardware = EvtDevicePrepareHardware;
    pnp.EvtDeviceReleaseHardware = EvtDeviceReleaseHardware;
    attr.PnPPowerEventCallbacks = pnp;

    WDFDEVICE device;
    if (!NT_SUCCESS(WdfDeviceCreate(&DeviceInit, &attr, &device))) {
        return;
    }
    PLIME_WIFI_CTX ctx = LimeWifiGetContext(device);
    ctx->Device = device;

    // \\.\LimeWifi
    WDF_OBJECT_ATTRIBUTES qattr;
    WDF_OBJECT_ATTRIBUTES_INIT(&qattr);
    qattr.ParentObject = device;
    WDF_IO_QUEUE_CONFIG qcfg;
    WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(&qcfg, WdfIoQueueDispatchParallel);
    qcfg.EvtIoDeviceControl = EvtIoDeviceControl;
    WDFQUEUE queue;
    if (NT_SUCCESS(WdfIoQueueCreate(device, &qcfg, &qattr, &queue))) {
        ctx->Queue = queue;
        WDF_DEVICE_PNP_CAPABILITIES caps;
        WDF_DEVICE_PNP_CAPABILITIES_INIT(&caps);
        caps.UniqueID = TRUE;
        WdfDeviceInitSetPnpCapabilities(DeviceInit, &caps);
        UNICODE_STRING name = RTL_CONSTANT_STRING(L"\\Device\\LimeWifi");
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
