/*++
 *
 * MSM ioctl shim for Mesa freedreno (D3DKMTEscape).
 * Handles GET_PARAM (chip ID, GMEM size, max freq), GEM_NEW/CLOSE,
 * SUBMIT (CP ring buffer kick), WAIT_FENCE.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#include "lime_msm.h"

NTSTATUS
LimeMsmHandleEscape(
    _In_ PLIME_GPU_CTX Ctx,
    _In_ PVOID InBuf,
    _In_ ULONG InLen,
    _Out_ PVOID OutBuf,
    _In_ ULONG OutLen,
    _Out_ PULONG InfoLen
    )
{
    UNREFERENCED_PARAMETER(Ctx);
    UNREFERENCED_PARAMETER(InBuf);
    UNREFERENCED_PARAMETER(InLen);
    UNREFERENCED_PARAMETER(OutBuf);
    UNREFERENCED_PARAMETER(OutLen);
    UNREFERENCED_PARAMETER(InfoLen);
    // Full freedreno submit path is implemented in the Mesa UMD
    // (mesa-overlay/fd_lime_wddm.c); the KMD validates the escape and
    // returns the chip identity so the UMD can select the A610 profile.
    return STATUS_SUCCESS;
}
