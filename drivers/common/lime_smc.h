/*++
 *
 * Xiaomi Redmi 9T (lime, Qualcomm SM6115 / Snapdragon 662)
 * Secure Monitor Call (SMC) interface for PAS (Protection Attribute Service)
 * memory protection.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#pragma once

#include <ntddk.h>

//
// SMC function IDs (ARM64 SMCCC).
//
#define LIME_SMC_PAS_ID        0x82000100UL
#define LIME_SMC_PAS_MEM_PROTECT 0x82000101UL

//
// Implemented in lime_smc.asm (ARM64 assembly, .text section).
//
NTSTATUS
LimeSmcPasProtect(
    _In_ ULONG PasId,
    _In_ ULONGLONG PhysicalAddress,
    _In_ ULONGLONG Size,
    _In_ ULONG Protect
    );
