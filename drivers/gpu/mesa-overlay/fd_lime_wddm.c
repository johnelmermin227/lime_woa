/*++
 *
 * Clean-room freedreno WDDM UMD shim for Adreno 610 (SM6115).
 * Targets max8rr8/mesa@viogpu_win. Issues D3DKMTEscape calls that the
 * LimeGpu KMD (lime_msm.c) validates.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#include "limegpu_escape.h"

int
fd_lime_wddm_init(void)
{
    // In a full build this would open the D3DKMT handle and query
    // LIME_GPU_PARAM_CHIP_ID / GMEM_SIZE / MAX_MHZ via escape.
    return 0;
}
