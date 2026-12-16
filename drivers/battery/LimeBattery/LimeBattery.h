/*++
 *
 * Xiaomi Redmi 9T (lime, SM6115) — PMI632 Battery (ACPI\LIME0002).
 * KMDF battc.sys miniclass: PMI632 SPMI v5 observer, ATL LUT + 60 mOhm IR
 * compensation, 2 s WDFTIMER polling.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#pragma once

#include <ntddk.h>
#include <wdf.h>
#include <battdef.h>
#include <battmini.h>
#include "..\..\common\lime_hw.h"
#include "..\..\common\lime_log.h"

// PMI632 QGAUGE registers
#define QG_SUBTYPE        0x05UL
#define QG_STATUS1        0x08UL
#define QG_INT_RT_STS     0x10UL
#define QG_S7_PON_OCV_V   0x70UL
#define QG_S3_GOOD_OCV_V  0x74UL
#define QG_S2_NORMAL_AVG_V 0x80UL
#define QG_LAST_ADC_V     0xC0UL
#define QG_LAST_ADC_I     0xC2UL

// PMI632 SMB5
#define CHGR_STATUS1      0x06UL
#define BATIF_INT_RT_STS  0x10UL
#define USBIN_INT_RT_STS  0x10UL

// Pack: BN62 6000 mAh HV 4.45 V, nom 3870 mV, design 23220 mWh, FCC 5992 mAh
#define LIME_BATT_DESIGN_MWH  23220UL
#define LIME_BATT_FCC_MWH     23189UL
#define LIME_BATT_NOM_MV      3870UL
#define LIME_BATT_RINT_MOHM   60UL

typedef struct _LIME_BATTERY_CTX {
    WDFDEVICE   Device;
    WDFTIMER    PollTimer;
    PUCHAR      SpmiMapped;    // SPMI arbiter base (0x01C40000)
    ULONG       SpmiLength;
    ULONG       ApQG;          // QGAUGE APID (0xFFFF = unresolved)
    ULONG       ApCH;          // CHGR APID
    ULONG       ApBI;          // BATIF APID
    ULONG       ApUS;          // USBIN APID
    ULONG       QgCurrentLsb;  // nA per LSB (152588 = 5A, 305176 = 10A)
    ULONG       LastSocTenths; // 0..1000
    BOOLEAN     Seeded;
} LIME_BATTERY_CTX, *PLIME_BATTERY_CTX;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(LIME_BATTERY_CTX, LimeBatteryGetContext);

NTSTATUS LimeBatteryHwInit(_In_ PLIME_BATTERY_CTX Ctx);
ULONG LimeBatteryHwRead32(_In_ PLIME_BATTERY_CTX Ctx, _In_ ULONG Apid, _In_ ULONG Reg, _In_ ULONG Bytes);
ULONG LimeBatteryHwVoltageMv(_In_ PLIME_BATTERY_CTX Ctx);
LONG  LimeBatteryHwCurrentMa(_In_ PLIME_BATTERY_CTX Ctx, _Out_ PBOOLEAN IsCharging);
ULONG LimeBatteryHwSocTenths(_In_ PLIME_BATTERY_CTX Ctx, _In_ ULONG VoltageMv);
