/*++
 *
 * WDDM 1.3 DDI: CreateDevice / DestroyDevice, VidPN, post-display,
 * D3DKMTEscape dispatch to the MSM shim.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#include "lime_ddi.h"

NTSTATUS
LimeDdiCreateDevice(
    _In_ PLIME_GPU_CTX Ctx
    )
{
    UNREFERENCED_PARAMETER(Ctx);
    return STATUS_SUCCESS;
}

VOID
LimeDdiDestroyDevice(
    _In_ PLIME_GPU_CTX Ctx
    )
{
    UNREFERENCED_PARAMETER(Ctx);
}
