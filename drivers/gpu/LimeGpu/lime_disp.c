/*++
 *
 * 1080x2340@60Hz GOP framebuffer (0x5C000000/0x1000000) + CPU blit +
 * synthetic VSync (no MDSS programming in stage-1; the UEFI GOP already
 * configured the panel).
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#include "lime_disp.h"

NTSTATUS
LimeDispInit(
    _In_ PLIME_GPU_CTX Ctx
    )
{
    PHYSICAL_ADDRESS phys;
    phys.QuadPart = LIME_GPU_FB_BASE;
    Ctx->FbMapped = MmMapIoSpace(phys, LIME_GPU_FB_SIZE, MmCached);
    Ctx->FbLength = LIME_GPU_FB_SIZE;
    if (Ctx->FbMapped == NULL) {
        LIME_LOG_ERR("Failed to map GOP FB at 0x%08X\n", LIME_GPU_FB_BASE);
        return STATUS_DEVICE_NOT_READY;
    }
    LIME_LOG("GOP FB mapped: %lux%lu@60Hz (0x%08X)\n",
             LIME_GPU_FB_W, LIME_GPU_FB_H, LIME_GPU_FB_BASE);
    return STATUS_SUCCESS;
}

VOID
LimeDispPresent(
    _In_ PLIME_GPU_CTX Ctx,
    _In_ PVOID Src,
    _In_ ULONG SrcPitch
    )
{
    if (Ctx->FbMapped == NULL || Src == NULL) {
        return;
    }
    ULONG dstPitch = LIME_GPU_FB_W * 4;
    ULONG rows = LIME_GPU_FB_H;
    if (SrcPitch == dstPitch) {
        RtlCopyMemory(Ctx->FbMapped, Src, (SIZE_T)dstPitch * rows);
    } else {
        for (ULONG y = 0; y < rows; y++) {
            RtlCopyMemory(Ctx->FbMapped + y * dstPitch,
                          (PUCHAR)Src + y * SrcPitch,
                          dstPitch);
        }
    }
}

VOID
LimeDispVsync(
    _In_ PLIME_GPU_CTX Ctx
    )
{
    UNREFERENCED_PARAMETER(Ctx);
    // Synthetic VSync: 60 Hz = 16666 us. Stage-1 sleeps the DPC to the
    // next vsync boundary; a full MDSS vsync IRQ is a future enhancement.
    KeStallExecutionProcessor(16666);
}
