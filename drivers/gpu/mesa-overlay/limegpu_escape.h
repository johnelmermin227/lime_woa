/*++
 *
 * Clean-room MSM escape header for the Mesa freedreno WDDM UMD.
 * Target: max8rr8/mesa@viogpu_win (freedreno/d3d10umd).
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#pragma once

#include <stdint.h>

#define LIME_GPU_CHIP_ID   0x06010000U
#define LIME_GPU_GMEM_SIZE 0x00021000U
#define LIME_GPU_MAX_MHZ   950U

struct lime_gpu_param {
    uint32_t param;
    uint32_t value;
};

#define LIME_GPU_PARAM_CHIP_ID   0
#define LIME_GPU_PARAM_GMEM_SIZE 1
#define LIME_GPU_PARAM_MAX_MHZ   2
