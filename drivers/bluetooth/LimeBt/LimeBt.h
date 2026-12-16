/*++
 *
 * Xiaomi Redmi 9T (lime, SM6115) — WCN3990 Bluetooth (ACPI\LIME0005).
 * GENI UART3, BT_EN GPIO87, skip TLV patches on ROM 0x00000102, optional
 * EDL_WRITE_BDADDR, IOCTL_BTHX_* + \\.\LimeBt.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#pragma once

#include <ntddk.h>
#include <wdf.h>
#include "..\..\common\lime_hw.h"
#include "..\..\common\lime_log.h"

#define LIME_BT_UART_BASE     0x04A8C000UL
#define LIME_BT_UART_SIZE     0x4000UL
#define LIME_BT_IRQ_GSIV      362UL
#define LIME_BT_EN_GPIO       87UL
#define LIME_BT_SOC_ID        0x40070120UL
#define LIME_BT_ROM_VER       0x00000102UL

#define IOCTL_BTHX_GET_STATUS 0x80003000UL
#define IOCTL_BTHX_GET_BDADDR 0x80003004UL
#define IOCTL_BTHX_SET_BDADDR 0x80003008UL

typedef struct _LIME_BT_CTX {
    WDFDEVICE   Device;
    WDFQUEUE    Queue;
    PUCHAR      UartMapped;
    ULONG       UartLength;
    UCHAR       BdAddr[6];
    BOOLEAN     Powered;
} LIME_BT_CTX, *PLIME_BT_CTX;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(LIME_BT_CTX, LimeBtGetContext);
