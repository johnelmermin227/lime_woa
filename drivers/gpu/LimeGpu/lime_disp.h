/*++
 *
 * 1080x2340@60Hz GOP framebuffer + CPU blit + synthetic VSync.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#pragma once

#include "LimeGpu.h"

NTSTATUS LimeDispInit(_In_ PLIME_GPU_CTX Ctx);
VOID LimeDispPresent(_In_ PLIME_GPU_CTX Ctx, _In_ PVOID Src, _In_ ULONG SrcPitch);
VOID LimeDispVsync(_In_ PLIME_GPU_CTX Ctx);
