/*++
 *
 * Xiaomi Redmi 9T (lime, SM6115) — LPASS / WCD9375 Audio stage-1.
 * ACPI\LIME0006, ADSP PAS 1, PM6125 rail probe, opt-in audio.rpm, WCD9375
 * rst GPIO92, SWR0/SWR1/macro probe, SE1 I2C1 WSA8815 probe.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#pragma once

#include <ntddk.h>
#include <wdf.h>
#include "..\..\common\lime_hw.h"
#include "..\..\common\lime_log.h"
#include "..\..\common\lime_rpm.h"
#include "..\..\common\lime_smc.h"

#define LIME_AUDIO_ADSP_BASE  0x53800000UL
#define LIME_AUDIO_ADSP_SIZE  0x02200000UL
#define LIME_AUDIO_WCD_RST    92UL
#define LIME_AUDIO_WSA_PD     106UL
#define LIME_AUDIO_WSA_DIG    0x07UL
#define LIME_AUDIO_WSA_ANA    0x22UL

typedef struct _LIME_AUDIO_CTX {
    WDFDEVICE   Device;
    PUCHAR      AdspMapped;
    ULONG       AdspLength;
    BOOLEAN     AdspProtected;
    BOOLEAN     WcdResetDone;
    BOOLEAN     WsaProbed;
} LIME_AUDIO_CTX, *PLIME_AUDIO_CTX;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(LIME_AUDIO_CTX, LimeAudioGetContext);
