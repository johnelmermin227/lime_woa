/*++
 *
 * Xiaomi Redmi 9T (lime, SM6115) — Novatek NT36672A SPI Touch Controller.
 * KMDF + VHF HID minidriver (ACPI\LIME0001).
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#pragma once

#include <ntddk.h>
#include <wdf.h>
#include <vhf.h>
#include <hidport.h>
#include "..\..\common\lime_hw.h"
#include "..\..\common\lime_log.h"

#define LIME_TOUCH_SE_BASE      0x04A88000UL
#define LIME_TOUCH_SE_SIZE      0x4000UL
#define LIME_TOUCH_IRQ_GSIV     361UL
#define LIME_TOUCH_IRQ_GPIO     93UL
#define LIME_TOUCH_RST_GPIO     103UL
#define LIME_TOUCH_PANEL_W      1080UL
#define LIME_TOUCH_PANEL_H      2340UL
#define LIME_TOUCH_MAX_CONTACTS 10UL
#define LIME_TOUCH_SPI_MAX_HZ   9600000UL

// NT36672A register map (byte addresses in controller xdata)
#define NT36_EVENT_BUF      0x21C00UL
#define NT36_BOOT_RDY       0x3F10DUL
#define NT36_BLD_LEN        0x3F10EUL
#define NT36_BLD_DES        0x3F114UL
#define NT36_ILM_LEN        0x3F118UL
#define NT36_ILM_DES        0x3F128UL
#define NT36_DLM_DES        0x3F12CUL
#define NT36_DLM_LEN        0x3F130UL
#define NT36_G_ILM_CRC      0x3F100UL
#define NT36_G_DLM_CRC      0x3F104UL
#define NT36_DMA_CRC_EN     0x3F132UL
#define NT36_BLD_CRC_EN     0x3F30EUL
#define NT36_SPI_RD_FAST    0x3F310UL
#define NT36_SWRST_N8       0x3F0FEUL
#define NT36_ENG_RST        0x7FFF80UL
#define NT36_TRIM           0x1F64EUL

#define NT36_PKT_SIZE       65UL
#define NT36_ESD_OK1        0xFDUL
#define NT36_ESD_OK2        0xFEUL
#define NT36_ESD_OK3        0x77UL

typedef struct _LIME_TOUCH_CTX {
    WDFDEVICE       Device;
    WDFQUEUE        Queue;
    VHFDEVICE       VhfDevice;
    WDFINTERRUPT    Interrupt;
    WDFTIMER        PollTimer;
    WDFDEVICE       SpbController;   // Qualcomm SPB (GENI SPI) controller
    PHYSICAL_ADDRESS SpbPhys;
    ULONG           SpbLength;
    PUCHAR          SpbMapped;
    BOOLEAN         IrqEnabled;
    BOOLEAN         Polling;
    UCHAR           ReportBuf[NT36_PKT_SIZE];
    UCHAR           HidReport[64];
} LIME_TOUCH_CTX, *PLIME_TOUCH_CTX;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(LIME_TOUCH_CTX, LimeTouchGetContext);

NTSTATUS
LimeTouchHwInit(
    _In_ PLIME_TOUCH_CTX Ctx
    );

NTSTATUS
LimeTouchHwReadReport(
    _In_ PLIME_TOUCH_CTX Ctx,
    _Out_ PUCHAR *Report,
    _Out_ PUSHORT ReportLen
    );

VOID
LimeTouchHwReset(
    _In_ PLIME_TOUCH_CTX Ctx
    );
