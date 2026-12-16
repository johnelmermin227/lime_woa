/*++
 *
 * Xiaomi Redmi 9T (lime, Qualcomm SM6115 / Snapdragon 662)
 * Shared kernel logging helpers.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#pragma once

#include <ntddk.h>

//
// DbgPrintEx wrapper. Use LIME_LOG("...") for normal tracing and
// LIME_LOG_ERR("...") for error paths. All drivers link this header-only
// helper so log prefixes stay consistent.
//
#define LIME_LOG(fmt, ...) \
    DbgPrintEx(DPFLTR_DEFAULT_ID, DPFLTR_ERROR_LEVEL, "[Lime] " fmt, __VA_ARGS__)

#define LIME_LOG_ERR(fmt, ...) \
    DbgPrintEx(DPFLTR_DEFAULT_ID, DPFLTR_ERROR_LEVEL, "[Lime][ERR] " fmt, __VA_ARGS__)
