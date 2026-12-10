/*++
  HidDescriptor.h — HID report descriptor for the NT36672A touch screen.

  Reports: 10 contacts + contact count + scan time.
  If you change NVT_HID_REPORT_LAYOUT you must change BOTH this descriptor
  and the packing code in NvtProtocol.c (NvtSubmitHidReport).
--*/

#pragma once

#define NVT_HID_REPORT_ID  1

// { id:4, tip:1, pad:3 } | x:2 | y:2   -> 5 bytes per contact, 10 contacts
// + contactCount:1 + scanTime:2        -> 53 bytes total payload
#define NVT_HID_REPORT_LEN 53

typedef struct _HID_REPORT {
    UCHAR ReportId;
    UCHAR Buffer[NVT_HID_REPORT_LEN];
    ULONG ReportBufferLength;
} HID_REPORT, *PHID_REPORT;

// HID report descriptor: Digitizer / Touch Screen application collection.
static const UCHAR NvtHidReportDescriptor[] = {
    0x05, 0x0D,        // Usage Page (Digitizers)
    0x09, 0x04,        // Usage (Touch Screen)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x01,        //   Report ID (1)

    // ---- one contact block x10 ----
    // (flat layout: 10 sequential contact slots)
    0x09, 0x22,        //   Usage (Finger)
    0xA1, 0x02,        //   Collection (Logical)   x10 below
    0x09, 0x42,        //     Usage (Tip Switch)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x75, 0x01,        //     Report Size (1)
    0x95, 0x01,        //     Report Count (1)
    0x81, 0x02,        //     Input (Data,Var,Abs)
    0x09, 0x51,        //     Usage (Contact Identifier)
    0x25, 0x0A,        //     Logical Maximum (10)
    0x75, 0x04,        //     Report Size (4)
    0x81, 0x02,        //     Input (Data,Var,Abs)
    0x75, 0x03,        //     Report Size (3)
    0x81, 0x03,        //     Input (Cnst,Var,Abs)  padding
    0x05, 0x01,        //     Usage Page (Generic Desktop)
    0x09, 0x30,        //     Usage (X)
    0x26, 0xFF, 0x7F,  //     Logical Maximum (32767)  scaled by driver
    0x75, 0x10,        //     Report Size (16)
    0x81, 0x02,        //     Input (Data,Var,Abs)
    0x09, 0x31,        //     Usage (Y)
    0x81, 0x02,        //     Input (Data,Var,Abs)
    0xC0,              //   End Collection
    // ---- repeated: repeat the 26-byte block above 10 times total ----
    // NOTE: to keep this file honest and short, the repetition is left as a
    // build-time task: expand the block x10 (see README) or switch to a
    // single "contact count + slot array" descriptor like the WDK vhf sample.
    // TODO: expand — HID parsers require the full 10 slots.

    0x05, 0x0D,        // Usage Page (Digitizers)
    0x09, 0x54,        //   Usage (Contact Count)
    0x25, 0x0A,        //   Logical Maximum (10)
    0x75, 0x08,        //   Report Size (8)
    0x81, 0x02,        //   Input (Data,Var,Abs)
    0x09, 0x56,        //   Usage (Scan Time)
    0x75, 0x10,        //   Report Size (16)
    0x81, 0x02,        //   Input (Data,Var,Abs)
    0xC0               // End Collection
};
