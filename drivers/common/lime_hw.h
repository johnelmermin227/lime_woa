/*++
 *
 * Xiaomi Redmi 9T (lime, Qualcomm SM6115 / Snapdragon 662)
 * Shared hardware constants: TLMM, GCC, GENI QUPv3, SPMI v5, reserved DDR.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#pragma once

#include <ntddk.h>

//
// TLMM (pinctrl) — 0x00400000 / 0xC00000, GIC SPI 259.
// Banks: WEST +0x100000, SOUTH +0x500000, EAST +0x900000, stride 0x1000.
//
#define LIME_TLMM_BASE        0x00400000UL
#define LIME_TLMM_WEST        0x00100000UL
#define LIME_TLMM_SOUTH       0x00500000UL
#define LIME_TLMM_EAST        0x00900000UL
#define LIME_TLMM_STRIDE      0x1000UL
#define LIME_TLMM_CTL         0x00UL
#define LIME_TLMM_IO          0x04UL
#define LIME_TLMM_INTR_CFG    0x08UL
#define LIME_TLMM_INTR_STATUS 0x0CUL
#define LIME_TLMM_FUNC1       1UL

#define LIME_GPIO_QUARTZ_19M2   0UL   // TCXO
#define LIME_GPIO_QUARTZ_7M3728 1UL   // not used; GCC src2 = GPLL0_AUX2

//
// GCC (clock controller) — 0x01400000 / 0x200000.
//
#define LIME_GCC_BASE         0x01400000UL
#define LIME_GCC_QUP0_VOTE    0x7900CUL
#define LIME_GCC_QUP0_M_AHB   0x1F004UL
#define LIME_GCC_QUP0_S_AHB   0x1F008UL
#define LIME_GCC_QUP0_CORE    0x1F00CUL
#define LIME_GCC_QUP0_CORE2X  0x1F014UL
#define LIME_GCC_QUP0_S1      0x1F274UL
#define LIME_GCC_QUP0_S2      0x1F3A4UL
#define LIME_GCC_QUP0_S3      0x1F4D4UL

//
// GENI QUPv3 (Serial Engine) register offsets.
//
#define LIME_GENI_FW_REV_PROTOCOL 0x68UL
#define LIME_GENI_SER_M_CLK_CFG    0x48UL
#define LIME_GENI_SER_S_CLK_CFG    0x4CUL
#define LIME_GENI_CP_CFG           0x224UL
#define LIME_GENI_CP_POL           0x230UL
#define LIME_GENI_DEMUX_INV        0x24CUL
#define LIME_GENI_DEMUX_SEL        0x250UL
#define LIME_GENI_TRANS_CFG        0x25CUL
#define LIME_GENI_WORD_LEN         0x268UL
#define LIME_GENI_TX_LEN           0x26CUL
#define LIME_GENI_RX_LEN           0x270UL
#define LIME_GENI_DELAY_COUNTERS   0x278UL
#define LIME_GENI_TX_TRANS_CFG     0x25CUL
#define LIME_GENI_TX_WORD_LEN      0x268UL
#define LIME_GENI_TX_STOP          0x26CUL
#define LIME_GENI_TX_LEN_U         0x270UL
#define LIME_GENI_RX_TRANS_CFG     0x280UL
#define LIME_GENI_RX_WORD_LEN      0x28CUL
#define LIME_GENI_RX_STALE         0x294UL
#define LIME_GENI_TX_PARITY        0x2A4UL
#define LIME_GENI_RX_PARITY        0x2A8UL
#define LIME_GENI_MANUAL_RFR       0x2ACUL
#define LIME_GENI_S_CMD0           0x630UL
#define LIME_GENI_S_CMD_CTRL       0x634UL
#define LIME_GENI_S_IRQ_STATUS     0x640UL
#define LIME_GENI_S_IRQ_EN         0x644UL
#define LIME_GENI_S_IRQ_CLEAR      0x648UL

#define LIME_GENI_OP_TX          1UL
#define LIME_GENI_OP_RX          2UL
#define LIME_GENI_OP_TX_RX       7UL
#define LIME_GENI_OP_CS_ASSERT   8UL
#define LIME_GENI_OP_CS_DEASSERT 9UL

//
// SPMI PMIC Arbiter v5 — 0x01C40000, EE0 observer 0x03E00000 stride 0x80.
//
#define LIME_SPMI_BASE        0x01C40000UL
#define LIME_SPMI_APID_MAP    0x900UL
#define LIME_SPMI_APID_COUNT  512UL
#define LIME_SPMI_OBSRVR_BASE 0x03E00000UL
#define LIME_SPMI_OBSRVR_STRIDE 0x80UL
#define LIME_SPMI_OBSRVR_CMD     0x00UL
#define LIME_SPMI_OBSRVR_STATUS  0x08UL
#define LIME_SPMI_OBSRVR_RDATA0  0x18UL
#define LIME_SPMI_OBSRVR_RDATA1  0x1CUL

//
// Reserved DDR (must match MemoryMapLib.c).
//
#define LIME_DDR_XBL_AOP      0x45E00000UL
#define LIME_DDR_XBL_AOP_SZ   0x00140000UL
#define LIME_DDR_SEC_APPS     0x45FFF000UL
#define LIME_DDR_SEC_APPS_SZ  0x00001000UL
#define LIME_DDR_SMEM         0x46000000UL
#define LIME_DDR_SMEM_SZ      0x00200000UL
#define LIME_DDR_MODEM        0x4AB00000UL
#define LIME_DDR_MODEM_SZ     0x06900000UL
#define LIME_DDR_WLAN_MSA     0x51900000UL
#define LIME_DDR_WLAN_MSA_SZ  0x00100000UL
#define LIME_DDR_ADSP         0x53800000UL
#define LIME_DDR_ADSP_SZ      0x02200000UL
#define LIME_DDR_GPU_ZAP      0x55A15000UL
#define LIME_DDR_GPU_ZAP_SZ   0x00002000UL
#define LIME_DDR_FB           0x5C000000UL
#define LIME_DDR_FB_SZ        0x01000000UL
#define LIME_DDR_FB_W         1080UL
#define LIME_DDR_FB_H         2340UL

//
// RPM shared memory — 0x045F0000 / 0x7000 (TOC "grt0" in last 256 B).
//
#define LIME_RPM_MSG_RAM      0x045F0000UL
#define LIME_RPM_MSG_RAM_SZ   0x00007000UL
#define LIME_APCS_IPC0        0x0F111008UL

//
// PMIC SIDs (SPMI).
//
#define LIME_SID_PM6125_0      0UL
#define LIME_SID_PM6125_1      1UL
#define LIME_SID_PMI632_0      2UL
#define LIME_SID_PMI632_1      3UL

//
// PMI632 peripheral PPIDs (SID 2).
//
#define LIME_PMI632_CHGR      0x210UL
#define LIME_PMI632_BATIF     0x212UL
#define LIME_PMI632_USBIN     0x213UL
#define LIME_PMI632_QGAUGE    0x248UL
#define LIME_PMI632_SDAM      0x2B1UL

//
// PM6125 LDO base (SID 1): 0x4000 + 0x100 * (n - 1).
//
#define LIME_PM6125_LDO_BASE  0x4000UL
#define LIME_PM6125_LDO(n)    (LIME_PM6125_LDO_BASE + 0x100UL * ((n) - 1))
