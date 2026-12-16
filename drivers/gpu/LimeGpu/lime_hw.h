/*++
 *
 * Adreno 610 (SM6115) hardware programming: gpucc PLLs, RCG, SMMUv2 CB0,
 * CP ring buffer, UBWC config (hbb=14 -> 0x0B), zap PAS 13.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#pragma once

#include "LimeGpu.h"

// gpucc (0x05990000) offsets — CLK_ALPHA_PLL_TYPE_DEFAULT
#define GPUCC_PLL0_L        0x04UL
#define GPUCC_PLL0_ALPHA    0x08UL
#define GPUCC_PLL0_ALPHA_U  0x0CUL
#define GPUCC_PLL0_USER     0x10UL
#define GPUCC_PLL0_USER_U   0x14UL
#define GPUCC_PLL0_CFG      0x18UL
#define GPUCC_PLL0_TEST     0x1CUL
#define GPUCC_PLL0_TEST_U   0x20UL
#define GPUCC_PLL0_STATUS   0x24UL
#define GPUCC_PLL1_BASE     0x100UL
#define GPUCC_GX_GFX3D_RCG  0x101CUL
#define GPUCC_GMU_RCG       0x1120UL
#define GPUCC_GX_BCR        0x1008UL
#define GPUCC_GX_GDSC       0x100CUL
#define GPUCC_CX_GDSC       0x106CUL

// CP dword registers
#define CP_RB_BASE          0x800UL
#define CP_RB_CNTL          0x802UL
#define CP_RB_WPTR          0x807UL
#define CP_SQE_CNTL         0x808UL
#define CP_SQE_INSTR_BASE   0x830UL
#define CP_RBBM_CLOCK_CNTL  0xAEUL

// UBWC: hbb=14 -> 0x0B (RB/TPL1/SP_NC_MODE_CNTL 0x8e08/0xb604/0xae02)
#define LIME_UBWC_HBB14     0x0BUL

NTSTATUS LimeHwInit(_In_ PLIME_GPU_CTX Ctx);
NTSTATUS LimeHwSetFreq(_In_ PLIME_GPU_CTX Ctx, _In_ ULONG Mhz);
NTSTATUS LimeHwZapProtect(_In_ PLIME_GPU_CTX Ctx);
VOID LimeHwCpStart(_In_ PLIME_GPU_CTX Ctx);
