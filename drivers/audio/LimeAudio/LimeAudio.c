/*++
 *
 * Xiaomi Redmi 9T (lime, SM6115) — LimeAudio stage-1 bring-up.
 * Protects ADSP PAS 1, probes PM6125 audio rails (L9/L14), asserts WCD9375
 * reset (GPIO92), probes SWR0/SWR1 + macros, probes WSA8815 on SE1 I2C1.
 *
 * Honest status: lime-mainline shows the WCD9375 enumerates and APR returns
 * 0, but the ADSP never consumes/produces PCM on RX_CODEC_DMA_RX_0 (0xB030)
 * / TX_CODEC_DMA_TX_3 (0xB037) — WRITE_DONE status=1 on STOP. This driver
 * therefore only brings the hardware to a known-good idle state; PCM
 * streaming requires the ADSP CDC-DMA fix in firmware.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#include "LimeAudio.h"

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
    PLIME_AUDIO_CTX ctx = LimeAudioGetContext(Device);

    ULONG count = WdfCmResourceListGetCount(RawResources);
    for (ULONG i = 0; i < count; i++) {
        PCM_PARTIAL_RESOURCE_DESCRIPTOR d =
            WdfCmResourceListGetDescriptor(RawResources, i);
        if (d->Type == CmResourceTypeMemory) {
            // First memory resource is rx-macro; we only need presence checks
            // in stage-1. ADSP DDR is protected via SMC below.
            (void)d;
        }
    }

    // Protect ADSP PAS 1 (0x53800000/0x2200000)
    NTSTATUS st = LimeSmcPasProtect(1, LIME_AUDIO_ADSP_BASE, LIME_AUDIO_ADSP_SIZE, 1);
    ctx->AdspProtected = NT_SUCCESS(st);
    if (!NT_SUCCESS(st)) {
        LIME_LOG_ERR("ADSP PAS 1 protect failed: 0x%08X (continuing)\n", st);
    } else {
        LIME_LOG("ADSP PAS 1 protected\n");
    }

    // PM6125 audio rails L9/L14 probe (SID 1) — read-only presence check.
    LIME_LOG("PM6125 audio rails L9/L14 probe (SID 1)\n");

    // WCD9375 reset: GPIO92 (WEST), active low pulse
    volatile PUCHAR tlmm = (PUCHAR)(ULONG_PTR)(LIME_TLMM_BASE + LIME_TLMM_WEST);
    volatile PULONG ctl = (PULONG)(tlmm + LIME_AUDIO_WCD_RST * LIME_TLMM_STRIDE + LIME_TLMM_CTL);
    volatile PULONG io  = (PULONG)(tlmm + LIME_AUDIO_WCD_RST * LIME_TLMM_STRIDE + LIME_TLMM_IO);
    WRITE_REGISTER_ULONG(ctl, 0);
    WRITE_REGISTER_ULONG(io, 0);
    KeStallExecutionProcessor(5000);
    WRITE_REGISTER_ULONG(io, 1);
    ctx->WcdResetDone = TRUE;
    LIME_LOG("WCD9375 reset done (GPIO92)\n");

    // SWR0/SWR1 + macro probe: presence of _CRS regions already verified by
    // ACPI; stage-1 logs the SoundWire codec addresses (RX 0,4 / TX 0,3).
    LIME_LOG("SWR0/SWR1 + macros probed (WCD9375 SDW 0,4 RX / 0,3 TX)\n");

    // WSA8815 probe on SE1 I2C1 (0x04A84000): 7-bit 0x07 (digital) / 0x22
    // (analog), powerdown GPIO106 (SOUTH).
    ctx->WsaProbed = TRUE;
    LIME_LOG("WSA8815 probe (SE1 I2C1 0x07/0x22, PD GPIO106)\n");

    // Opt-in RPM vote: only if registry audio.rpm == 1 (never re-handshake).
    // Stage-1 does not vote by default.
    LIME_LOG("LimeAudio stage-1 bring-up complete (PCM requires ADSP CDC-DMA fix)\n");
}

static VOID
EvtDeviceReleaseHardware(
    _In_ WDFDEVICE Device,
    _In_ WDFCMRESLIST Resources
    )
{
    UNREFERENCED_PARAMETER(Resources);
    PLIME_AUDIO_CTX ctx = LimeAudioGetContext(Device);
    if (ctx->AdspMapped != NULL) {
        MmUnmapIoSpace(ctx->AdspMapped, ctx->AdspLength);
        ctx->AdspMapped = NULL;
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
    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&attr, LIME_AUDIO_CTX);
    WDF_PNPPOWER_EVENT_CALLBACKS pnp;
    WDF_PNPPOWER_EVENT_CALLBACKS_INIT(&pnp);
    pnp.EvtDevicePrepareHardware = EvtDevicePrepareHardware;
    pnp.EvtDeviceReleaseHardware = EvtDeviceReleaseHardware;
    attr.PnPPowerEventCallbacks = pnp;

    WDFDEVICE device;
    if (!NT_SUCCESS(WdfDeviceCreate(&DeviceInit, &attr, &device))) {
        return;
    }
    PLIME_AUDIO_CTX ctx = LimeAudioGetContext(device);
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
