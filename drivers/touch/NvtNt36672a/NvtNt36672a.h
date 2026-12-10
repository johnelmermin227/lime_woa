/*++
  NvtNt36672a.h — device context for the Novatek NT36672A touch driver.
  Experimental Windows-on-Arm driver for Xiaomi Redmi 9T (lime).
--*/

#pragma once

#include <ntddk.h>
#include <wdf.h>

#define NVT_POOL_TAG 'vt36'

typedef struct _NVT_FINGER {
    UINT16  X;
    UINT16  Y;
    UINT8   Id;        // 1..10, 0 = unused
    BOOLEAN Down;
    UINT8   Pressure;
    UINT8   Area;
} NVT_FINGER;

typedef struct _NVT_DEVICE_CONTEXT {
    WDFDEVICE   WdfDevice;
    WDFIOTARGET SpbTarget;      // SPB (SPI) connection to the controller
    PVOID       VhfHandle;      // VHF handle (virtual HID device)
    WDFWORKITEM ReadWorkItem;
    WDFTIMER    PollTimer;      // bring-up polling mode (no IRQ needed)
    WDFINTERRUPT Interrupt;     // GPIO interrupt from the controller (IRQ mode)

    BOOLEAN     UsePolling;     // TRUE until IRQ routing is verified
    UINT16      MaxX;           // logical size reported to Windows
    UINT16      MaxY;
    LONG        ActiveContacts;
} NVT_DEVICE_CONTEXT, *PNVT_DEVICE_CONTEXT;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(NVT_DEVICE_CONTEXT, NvtGetContext);
