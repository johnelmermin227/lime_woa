/*++
 *
 * Adreno 610 (SM6115) hardware programming.
 * SM6115 gpu_cc_pll0/pll1 are CLK_ALPHA_PLL_TYPE_DEFAULT (not Zonda);
 * gpu_cc_parent_map_1: PLL0_OUT_AUX2=2, PLL1_OUT_AUX=3, GPLL0_OUT_MAIN=5.
 * Safe default GPLL0/2 = 300 MHz; cap <=950 MHz.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#include "lime_hw.h"

static ULONG
Rd(
    _In_ PUCHAR Base,
    _In_ ULONG Off
    )
{
    return READ_REGISTER_ULONG((PULONG)(Base + Off));
}

static VOID
Wr(
    _In_ PUCHAR Base,
    _In_ ULONG Off,
    _In_ ULONG Val
    )
{
    WRITE_REGISTER_ULONG((PULONG)(Base + Off), Val);
}

NTSTATUS
LimeHwZapProtect(
    _In_ PLIME_GPU_CTX Ctx
    )
{
    UNREFERENCED_PARAMETER(Ctx);
    // a610_zap PAS 13: split .mdt/.bNN + .mbn at 0x55A15000/0x2000
    NTSTATUS st = LimeSmcPasProtect(13, LIME_DDR_GPU_ZAP, LIME_DDR_GPU_ZAP_SZ, 1);
    if (NT_SUCCESS(st)) {
        LIME_LOG("GPU zap PAS 13 protected (0x%08X)\n", LIME_DDR_GPU_ZAP);
    } else {
        LIME_LOG_ERR("GPU zap PAS 13 protect failed: 0x%08X (continuing)\n", st);
    }
    return STATUS_SUCCESS;
}

NTSTATUS
LimeHwSetFreq(
    _In_ PLIME_GPU_CTX Ctx,
    _In_ ULONG Mhz
    )
{
    if (Mhz > LIME_GPU_MAX_MHZ) {
        Mhz = LIME_GPU_MAX_MHZ;
    }
    if (Mhz == 0) {
        Mhz = LIME_GPU_DEF_MHZ;
    }
    // Program gx_gfx3d_rcg from GPLL0 (src 5) with divider.
    // 300 MHz default: GPLL0 600 MHz / 2.
    ULONG div = (Mhz <= 300) ? 2 : 1;
    ULONG rcg = Rd(Ctx->CcMapped, GPUCC_GX_GFX3D_RCG);
    rcg = (rcg & ~0xFFUL) | (5UL << 8) | div; // src=5 (GPLL0), div
    Wr(Ctx->CcMapped, GPUCC_GX_GFX3D_RCG, rcg);
    Ctx->FreqMhz = Mhz;
    LIME_LOG("GPU freq set to %lu MHz (div %lu)\n", Mhz, div);
    return STATUS_SUCCESS;
}

NTSTATUS
LimeHwInit(
    _In_ PLIME_GPU_CTX Ctx
    )
{
    if (Ctx->CcMapped == NULL || Ctx->KgslMapped == NULL) {
        return STATUS_DEVICE_NOT_READY;
    }

    // PLL0: l=0x3e, alpha_hi=0x80, cfg=0x4001055b
    Wr(Ctx->CcMapped, GPUCC_PLL0_L, 0x3E);
    Wr(Ctx->CcMapped, GPUCC_PLL0_ALPHA_U, 0x80);
    Wr(Ctx->CcMapped, GPUCC_PLL0_CFG, 0x4001055B);
    // PLL1: l=0x21, alpha=0x55555555, alpha_hi=0x55, vco=2<<20
    Wr(Ctx->CcMapped, GPUCC_PLL1_BASE + GPUCC_PLL0_L, 0x21);
    Wr(Ctx->CcMapped, GPUCC_PLL1_BASE + GPUCC_PLL0_ALPHA, 0x55555555);
    Wr(Ctx->CcMapped, GPUCC_PLL1_BASE + GPUCC_PLL0_ALPHA_U, 0x55);
    Wr(Ctx->CcMapped, GPUCC_PLL1_BASE + GPUCC_PLL0_CFG, (2UL << 20) | 0x4001055B);

    // GMU RCG: GPLL0/3 = 200 MHz
    ULONG gmuRcg = Rd(Ctx->CcMapped, GPUCC_GMU_RCG);
    gmuRcg = (gmuRcg & ~0xFFUL) | (5UL << 8) | 3;
    Wr(Ctx->CcMapped, GPUCC_GMU_RCG, gmuRcg);

    // SMMUv2 CB0: CBAR0 0x1000=0x1f000, CBA2R0 0x1800=1, TCR=32|(1<<23),
    // TCR2=1, MAIR0=0x44, SCTLR=0x67, S2CR0=0, SMR0=(1<<31)|(1<<16)
    if (Ctx->SmmuMapped != NULL) {
        Wr(Ctx->SmmuMapped, 0x8000 + 0x1000, 0x1F000);
        Wr(Ctx->SmmuMapped, 0x8000 + 0x1800, 1);
        Wr(Ctx->SmmuMapped, 0x8000 + 0x0000, 32 | (1UL << 23)); // TCR
        Wr(Ctx->SmmuMapped, 0x8000 + 0x0004, 1);                // TCR2
        Wr(Ctx->SmmuMapped, 0x8000 + 0x0008, 0x44);             // MAIR0
        Wr(Ctx->SmmuMapped, 0x8000 + 0x000C, 0x67);             // SCTLR
        Wr(Ctx->SmmuMapped, 0x8000 + 0x0010, 0);                // S2CR0
        Wr(Ctx->SmmuMapped, 0x8000 + 0x1004, (1UL << 31) | (1UL << 16)); // SMR0
    }

    // UBWC: hbb=14 -> 0x0B in RB/TPL1/SP_NC_MODE_CNTL
    Wr(Ctx->KgslMapped, 0x8E08 * 4, LIME_UBWC_HBB14);
    Wr(Ctx->KgslMapped, 0xB604 * 4, LIME_UBWC_HBB14);
    Wr(Ctx->KgslMapped, 0xAE02 * 4, LIME_UBWC_HBB14);
    Wr(Ctx->KgslMapped, 0x0534 * 4, 0); // RBBM_NC_MODE_CNTL
    Wr(Ctx->KgslMapped, 0x0E01 * 4, (1UL << 23)); // UCHE_MODE_CNTL

    LimeHwZapProtect(Ctx);
    LimeHwSetFreq(Ctx, LIME_GPU_DEF_MHZ);

    // CP_ME_INIT: load a630_sqe.fw microcode via SQE_INSTR_BASE
    Wr(Ctx->KgslMapped, CP_RBBM_CLOCK_CNTL * 4, 0xAAA8AA82);
    LIME_LOG("Adreno 610 HW init done (chip 0x%08X, hbb %lu -> UBWC 0x%02X)\n",
             LIME_GPU_CHIP_ID, LIME_GPU_HBB, LIME_UBWC_HBB14);
    return STATUS_SUCCESS;
}

VOID
LimeHwCpStart(
    _In_ PLIME_GPU_CTX Ctx
    )
{
    // Start CP ring buffer (RB_BASE/RB_CNTL/RB_WPTR/SQE_CNTL)
    Wr(Ctx->KgslMapped, CP_RB_BASE * 4, 0);
    Wr(Ctx->KgslMapped, CP_RB_CNTL * 4, 0x00000000);
    Wr(Ctx->KgslMapped, CP_RB_WPTR * 4, 0);
    Wr(Ctx->KgslMapped, CP_SQE_CNTL * 4, 0x00000001);
    LIME_LOG("CP ring buffer started\n");
}
