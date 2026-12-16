/*++
 *
 * MSM ioctl shim for Mesa freedreno (D3DKMTEscape).
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#pragma once

#include "LimeGpu.h"

// MSM ioctls (subset used by freedreno/d3d10umd)
#define MSM_IOCTL_GET_PARAM   0x64006401UL
#define MSM_IOCTL_SUBMIT      0x64006402UL
#define MSM_IOCTL_WAIT_FENCE  0x64006403UL
#define MSM_IOCTL_GEM_NEW     0x64006404UL
#define MSM_IOCTL_GEM_CLOSE   0x64006405UL

NTSTATUS LimeMsmHandleEscape(
    _In_ PLIME_GPU_CTX Ctx,
    _In_ PVOID InBuf,
    _In_ ULONG InLen,
    _Out_ PVOID OutBuf,
    _In_ ULONG OutLen,
    _Out_ PULONG InfoLen
    );
