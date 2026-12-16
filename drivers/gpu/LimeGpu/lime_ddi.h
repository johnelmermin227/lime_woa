/*++
 *
 * WDDM 1.3 DDI entry points (Display + Render).
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#pragma once

#include "LimeGpu.h"

NTSTATUS LimeDdiCreateDevice(_In_ PLIME_GPU_CTX Ctx);
VOID LimeDdiDestroyDevice(_In_ PLIME_GPU_CTX Ctx);
