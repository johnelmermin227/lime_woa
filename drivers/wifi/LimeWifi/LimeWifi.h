/*++
 *
 * Xiaomi Redmi 9T (lime, SM6115) — WCN3990 Wi-Fi stage-1 bring-up.
 * ACPI\LIME0004, MPSS PAS 4, PM6125 rail probe, SMEM/SMP2P, SNOC 0x0C800000,
 * 12 CE IRQs (GSIV 390..401), fallback MAC, \\.\LimeWifi.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#pragma once

#include <ntddk.h>
#include <wdf.h>
#include "..\..\common\lime_hw.h"
#include "..\..\common\lime_log.h"
#include "..\..\common\lime_smc.h"

#define LIME_WIFI_SNOC_BASE   0x0C800000UL
#define LIME_WIFI_SNOC_SIZE   0x00800000UL
#define LIME_WIFI_MSA_BASE    0x51900000UL
#define LIME_WIFI_MSA_SIZE    0x00100000UL
#define LIME_WIFI_MSS_BASE    0x06080000UL
#define LIME_WIFI_IOMMU_SID   0x01A0UL

#define IOCTL_LIME_WIFI_GET_STATUS 0x80002000UL
#define IOCTL_LIME_WIFI_GET_MAC    0x80002004UL

typedef struct _LIME_WIFI_CTX {
    WDFDEVICE       Device;
    WDFQUEUE        Queue;
    WDFINTERRUPT    Interrupts[12];
    ULONG           IrqCount;
    PUCHAR          SnocMapped;
    ULONG           SnocLength;
    UCHAR           MacAddr[6];
    BOOLEAN         RailsOn;
    BOOLEAN         MpssProtected;
} LIME_WIFI_CTX, *PLIME_WIFI_CTX;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(LIME_WIFI_CTX, LimeWifiGetContext);
