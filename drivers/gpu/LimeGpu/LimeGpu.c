/*++
 *
 * Xiaomi Redmi 9T (lime, SM6115) — LimeGpu WDDM 1.3 Display+Render KMD.
 * ACPI\LIME0003, limegpu_d3d10.dll UMD, gpu.{disable,600,mhz,hbb,gmem}
 * registry flags, 1080x2340@60Hz GOP FB + CPU blit + synthetic VSync.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#include "LimeGpu.h"
#include "lime_hw.h"
#include "lime_disp.h"
#include "lime_ddi.h"
#include "lime_msm.h"

static VOID
EvtInterruptDpc(
    _In_ WDFINTERRUPT Interrupt,
    _In_ WDFDEVICE Device
    )
{
    UNREFERENCED_PARAMETER(Interrupt);
    PLIME_GPU_CTX ctx = LimeGpuGetContext(Device);
    LimeDispVsync(ctx);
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
    PLIME_GPU_CTX ctx = LimeGpuGetContext(Device);

    // Registry flags: gpu.disable (0/1), gpu.600 (force 600 MHz),
    // gpu.mhz (override MHz), gpu.hbb (override bank bit), gpu.gmem
    // (GMEM size override). Defaults: enabled, 300 MHz, hbb 14, GMEM 0x21000.
    ctx->FreqMhz = LIME_GPU_DEF_MHZ;
    ctx->Hbb = LIME_GPU_HBB;
    ctx->GmemEnabled = TRUE;

    ULONG count = WdfCmResourceListGetCount(RawResources);
    for (ULONG i = 0; i < count; i++) {
        PCM_PARTIAL_RESOURCE_DESCRIPTOR d =
            WdfCmResourceListGetDescriptor(RawResources, i);
        if (d->Type == CmResourceTypeMemory) {
            PHYSICAL_ADDRESS phys = d->u.Memory.Start;
            ULONG len = d->u.Memory.Length;
            ULONG base = (ULONG)phys.LowPart;
            PUCHAR mapped = MmMapIoSpace(phys, len, MmNonCached);
            if (base == LIME_GPU_KGSL_BASE) {
                ctx->KgslMapped = mapped; ctx->KgslLength = len;
            } else if (base == LIME_GPU_GMU_BASE) {
                ctx->GmuMapped = mapped; ctx->GmuLength = len;
            } else if (base == LIME_GPU_CC_BASE) {
                ctx->CcMapped = mapped; ctx->CcLength = len;
            } else if (base == LIME_GPU_SMMU_BASE) {
                ctx->SmmuMapped = mapped; ctx->SmmuLength = len;
            }
        } else if (d->Type == CmResourceTypeInterrupt) {
            WDF_INTERRUPT_CONFIG icfg;
            WDF_INTERRUPT_CONFIG_INIT_BY_RESOURCE(&icfg, d);
            icfg.EvtInterruptDpc = EvtInterruptDpc;
            WDFINTERRUPT intr;
            if (NT_SUCCESS(WdfInterruptCreate(Device, &icfg, WDF_NO_OBJECT_ATTRIBUTES, &intr))) {
                ctx->Interrupt = intr;
                WdfInterruptEnable(intr);
            }
        }
    }

    LimeHwInit(ctx);
    LimeDispInit(ctx);
    LimeDdiCreateDevice(ctx);
    LimeHwCpStart(ctx);
    LIME_LOG("Adreno 610 KMD ready (%lu MHz, hbb %lu, GMEM 0x%08X)\n",
             ctx->FreqMhz, ctx->Hbb, LIME_GPU_GMEM_SIZE);
}

static VOID
EvtDeviceReleaseHardware(
    _In_ WDFDEVICE Device,
    _In_ WDFCMRESLIST Resources
    )
{
    UNREFERENCED_PARAMETER(Resources);
    PLIME_GPU_CTX ctx = LimeGpuGetContext(Device);
    if (ctx->Interrupt != NULL) {
        WdfInterruptDisable(ctx->Interrupt);
    }
    LimeDdiDestroyDevice(ctx);
    if (ctx->FbMapped != NULL) {
        MmUnmapIoSpace(ctx->FbMapped, ctx->FbLength);
        ctx->FbMapped = NULL;
    }
    if (ctx->SmmuMapped != NULL) {
        MmUnmapIoSpace(ctx->SmmuMapped, ctx->SmmuLength);
        ctx->SmmuMapped = NULL;
    }
    if (ctx->CcMapped != NULL) {
        MmUnmapIoSpace(ctx->CcMapped, ctx->CcLength);
        ctx->CcMapped = NULL;
    }
    if (ctx->GmuMapped != NULL) {
        MmUnmapIoSpace(ctx->GmuMapped, ctx->GmuLength);
        ctx->GmuMapped = NULL;
    }
    if (ctx->KgslMapped != NULL) {
        MmUnmapIoSpace(ctx->KgslMapped, ctx->KgslLength);
        ctx->KgslMapped = NULL;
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
    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&attr, LIME_GPU_CTX);
    WDF_PNPPOWER_EVENT_CALLBACKS pnp;
    WDF_PNPPOWER_EVENT_CALLBACKS_INIT(&pnp);
    pnp.EvtDevicePrepareHardware = EvtDevicePrepareHardware;
    pnp.EvtDeviceReleaseHardware = EvtDeviceReleaseHardware;
    attr.PnPPowerEventCallbacks = pnp;

    WDFDEVICE device;
    if (!NT_SUCCESS(WdfDeviceCreate(&DeviceInit, &attr, &device))) {
        return;
    }
    PLIME_GPU_CTX ctx = LimeGpuGetContext(device);
    ctx->Device = device;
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
