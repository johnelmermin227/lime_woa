/*++
 *
 * Xiaomi Redmi 9T (lime, SM6115) — Adreno 610 WDDM 1.3 Display+Render KMD.
 * ACPI\LIME0003, limegpu_d3d10.dll UMD, 1080x2340@60Hz GOP FB + CPU blit.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#pragma once

#include <ntddk.h>
#include <wdf.h>
#include <d3dkmdt.h>
#include "..\..\common\lime_hw.h"
#include "..\..\common\lime_log.h"
#include "..\..\common\lime_smc.h"

#define LIME_GPU_KGSL_BASE    0x05900000UL
#define LIME_GPU_KGSL_SIZE    0x00040000UL
#define LIME_GPU_GMU_BASE     0x0596A000UL
#define LIME_GPU_GMU_SIZE     0x00026000UL
#define LIME_GPU_CC_BASE      0x05990000UL
#define LIME_GPU_CC_SIZE      0x00009000UL
#define LIME_GPU_SMMU_BASE    0x059A0000UL
#define LIME_GPU_SMMU_SIZE    0x00010000UL
#define LIME_GPU_IRQ_GSIV     209UL
#define LIME_GPU_CHIP_ID      0x06010000UL
#define LIME_GPU_GMEM_SIZE    0x00021000UL
#define LIME_GPU_HBB          14UL
#define LIME_GPU_MAX_MHZ      950UL
#define LIME_GPU_DEF_MHZ      300UL
#define LIME_GPU_FB_BASE      0x5C000000UL
#define LIME_GPU_FB_SIZE      0x01000000UL
#define LIME_GPU_FB_W         1080UL
#define LIME_GPU_FB_H         2340UL

typedef struct _LIME_GPU_CTX {
    WDFDEVICE       Device;
    PUCHAR          KgslMapped;
    ULONG           KgslLength;
    PUCHAR          GmuMapped;
    ULONG           GmuLength;
    PUCHAR          CcMapped;
    ULONG           CcLength;
    PUCHAR          SmmuMapped;
    ULONG           SmmuLength;
    PUCHAR          FbMapped;
    ULONG           FbLength;
    WDFINTERRUPT    Interrupt;
    ULONG           FreqMhz;
    ULONG           Hbb;
    BOOLEAN         GmemEnabled;
    BOOLEAN         Disabled;   // gpu.disable flag
} LIME_GPU_CTX, *PLIME_GPU_CTX;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(LIME_GPU_CTX, LimeGpuGetContext);
