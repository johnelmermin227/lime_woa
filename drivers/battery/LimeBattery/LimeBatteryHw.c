/*++
 *
 * Xiaomi Redmi 9T (lime, SM6115) — PMI632 SPMI v5 observer reads.
 * Read-only: never writes to PMIC peripherals.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#include "LimeBattery.h"

// ATL 25 C OCV LUT (descending mV) and matching SoC tenths
static const ULONG OcV[18] = {
    4430, 4388, 4323, 4205, 4091, 3999,
    3897, 3848, 3815, 3777, 3711, 3698,
    3676, 3632, 3574, 3495, 3374, 3000
};
static const ULONG OcP[18] = {
    1000, 960, 900, 800, 700, 600,
    500, 400, 300, 200, 100, 60,
    50, 40, 30, 20, 10, 0
};

static ULONG
ReadMmio32(
    _In_ PUCHAR Base,
    _In_ ULONG Offset
    )
{
    return READ_REGISTER_ULONG((PULONG)(Base + Offset));
}

static VOID
WriteMmio32(
    _In_ PUCHAR Base,
    _In_ ULONG Offset,
    _In_ ULONG Value
    )
{
    WRITE_REGISTER_ULONG((PULONG)(Base + Offset), Value);
}

ULONG
LimeBatteryHwRead32(
    _In_ PLIME_BATTERY_CTX Ctx,
    _In_ ULONG Apid,
    _In_ ULONG Reg,
    _In_ ULONG Bytes
    )
{
    if (Ctx->SpmiMapped == NULL || Apid >= 512 || Bytes == 0 || Bytes > 4) {
        return 0xFFFFFFFF;
    }
    ULONG obs = LIME_SPMI_OBSRVR_BASE + Apid * LIME_SPMI_OBSRVR_STRIDE;
    PUCHAR obsBase = (PUCHAR)(ULONG_PTR)(obs);
    // CMD = (1<<27) | (reg<<4) | (bytes-1)  [EXT_REG_READL = 1]
    ULONG cmd = (1UL << 27) | ((Reg & 0xFF) << 4) | (Bytes - 1);
    WriteMmio32(obsBase, LIME_SPMI_OBSRVR_CMD, cmd);
    for (ULONG i = 0; i < 200; i++) {
        ULONG st = ReadMmio32(obsBase, LIME_SPMI_OBSRVR_STATUS);
        if (st & 0x01) {
            if (st & 0x0E) {
                return 0xFFFFFFFF;
            }
            ULONG v = ReadMmio32(obsBase, LIME_SPMI_OBSRVR_RDATA0);
            if (Bytes == 1) {
                return v & 0xFF;
            }
            if (Bytes == 2) {
                return v & 0xFFFF;
            }
            return v;
        }
        KeStallExecutionProcessor(2);
    }
    return 0xFFFFFFFF;
}

NTSTATUS
LimeBatteryHwInit(
    _In_ PLIME_BATTERY_CTX Ctx
    )
{
    Ctx->ApQG = 0xFFFF; Ctx->ApCH = 0xFFFF;
    Ctx->ApBI = 0xFFFF; Ctx->ApUS = 0xFFFF;
    Ctx->QgCurrentLsb = 152588;

    // Scan APID map once: 0x01C40000 + 0x900 + 4*apid
    PUCHAR mapBase = Ctx->SpmiMapped + LIME_SPMI_APID_MAP;
    ULONG found = 0;
    for (ULONG apid = 0; apid < 512 && found < 4; apid++) {
        ULONG v = READ_REGISTER_ULONG((PULONG)(mapBase + apid * 4));
        if (v == 0) {
            continue;
        }
        ULONG ppid = (v >> 8) & 0x0FFF;
        if (ppid == LIME_PMI632_QGAUGE && Ctx->ApQG == 0xFFFF) {
            Ctx->ApQG = apid; found++;
        } else if (ppid == LIME_PMI632_CHGR && Ctx->ApCH == 0xFFFF) {
            Ctx->ApCH = apid; found++;
        } else if (ppid == LIME_PMI632_BATIF && Ctx->ApBI == 0xFFFF) {
            Ctx->ApBI = apid; found++;
        } else if (ppid == LIME_PMI632_USBIN && Ctx->ApUS == 0xFFFF) {
            Ctx->ApUS = apid; found++;
        }
    }

    // Detect 10A subtype
    if (Ctx->ApQG < 512) {
        ULONG sub = LimeBatteryHwRead32(Ctx, Ctx->ApQG, QG_SUBTYPE, 1);
        Ctx->QgCurrentLsb = (sub == 0x04) ? 305176 : 152588;
    }

    LIME_LOG("PMI632 APIDs QG=%lu CH=%lu BI=%lu US=%lu LSB=%lu\n",
             Ctx->ApQG, Ctx->ApCH, Ctx->ApBI, Ctx->ApUS, Ctx->QgCurrentLsb);
    return STATUS_SUCCESS;
}

ULONG
LimeBatteryHwVoltageMv(
    _In_ PLIME_BATTERY_CTX Ctx
    )
{
    ULONG raw = 0xFFFFFFFF;
    if (Ctx->ApQG < 512) {
        raw = LimeBatteryHwRead32(Ctx, Ctx->ApQG, QG_LAST_ADC_V, 2);
        if (raw == 0 || raw == 0xFFFFFFFF) {
            raw = LimeBatteryHwRead32(Ctx, Ctx->ApQG, QG_S2_NORMAL_AVG_V, 2);
        }
        if (raw == 0 || raw == 0xFFFFFFFF) {
            raw = LimeBatteryHwRead32(Ctx, Ctx->ApQG, QG_S3_GOOD_OCV_V, 2);
        }
        if (raw == 0 || raw == 0xFFFFFFFF) {
            raw = LimeBatteryHwRead32(Ctx, Ctx->ApQG, QG_S7_PON_OCV_V, 2);
        }
    }
    if (raw == 0 || raw == 0xFFFFFFFF || raw > 0xFFFF) {
        return 0;
    }
    // uV = 194637 * raw / 1000 -> mV = 194637 * raw / 1000000
    ULONGLONG mv = ((ULONGLONG)raw * 194637ULL) / 1000000ULL;
    if (mv < 2000 || mv > 5000) {
        return 0;
    }
    return (ULONG)mv;
}

LONG
LimeBatteryHwCurrentMa(
    _In_ PLIME_BATTERY_CTX Ctx,
    _Out_ PBOOLEAN IsCharging
    )
{
    ULONG raw = 0xFFFFFFFF;
    if (Ctx->ApQG < 512) {
        raw = LimeBatteryHwRead32(Ctx, Ctx->ApQG, QG_LAST_ADC_I, 2);
    }
    if (raw == 0xFFFFFFFF) {
        *IsCharging = FALSE;
        return 0;
    }
    // Signed 16-bit: +discharge / -charge
    LONG mag;
    if (raw > 0x7FFF) {
        mag = (LONG)(0x10000 - raw);
        *IsCharging = TRUE;
    } else {
        mag = (LONG)raw;
        *IsCharging = FALSE;
    }
    // uA = mag * LSB / 1000 -> mA = mag * LSB / 1000000
    ULONGLONG ua = ((ULONGLONG)mag * Ctx->QgCurrentLsb) / 1000ULL;
    return (LONG)(ua / 1000ULL);
}

ULONG
LimeBatteryHwSocTenths(
    _In_ PLIME_BATTERY_CTX Ctx,
    _In_ ULONG VoltageMv
    )
{
    if (VoltageMv >= OcV[0]) {
        return 1000;
    }
    if (VoltageMv <= OcV[17]) {
        return 0;
    }
    for (ULONG i = 0; i < 17; i++) {
        if (VoltageMv <= OcV[i] && VoltageMv > OcV[i + 1]) {
            ULONG dv = OcV[i] - OcV[i + 1];
            ULONG dp = OcP[i] - OcP[i + 1];
            ULONG v = VoltageMv - OcV[i + 1];
            ULONG soc = OcP[i + 1] + (v * dp) / dv;
            // Smooth against transients once seeded
            if (Ctx->Seeded) {
                soc = (Ctx->LastSocTenths * 3 + soc) / 4;
            }
            Ctx->LastSocTenths = soc;
            Ctx->Seeded = TRUE;
            return soc;
        }
    }
    return 0;
}
