/*++
 *
 * Xiaomi Redmi 9T (lime, Qualcomm SM6115 / Snapdragon 662)
 * RPM (Resource Power Manager) one-shot voter.
 *
 * IMPORTANT: The RPM GLINK FIFOs are live and owned by the running system.
 * Never re-handshake or reset them — doing so crashes the SoC. This header
 * only votes for already-published resources via the shared message RAM TOC.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#pragma once

#include <ntddk.h>

//
// Vote for an RPM resource by writing a single 32-bit value into the
// pre-published message RAM slot. Returns STATUS_SUCCESS on success.
// This is a one-shot operation: callers must not poll or retry in a loop.
//
NTSTATUS
LimeRpmVote(
    _In_ ULONG ResourceId,
    _In_ ULONG Value
    );
