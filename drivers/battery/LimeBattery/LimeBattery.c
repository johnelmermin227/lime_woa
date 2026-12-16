/*++
 *
 * Xiaomi Redmi 9T (lime, SM6115) — LimeBattery battc miniclass.
 * PMI632 SPMI v5 observer, ATL LUT + 60 mOhm IR compensation, 2 s WDFTIMER.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 *
--*/
#include "LimeBattery.h"

static VOID
EvtPollTimer(
    _In_ WDFTIMER Timer
    )
{
    UNREFERENCED_PARAMETER(Timer);
    // Polling is driven by MiniQueryStatistics; timer kept for future
    // charge-state change notifications.
}

static NTSTATUS
EvtMiniQueryTag(
    _In_ PVOID MiniClassDeviceContext,
    _Out_ PULONG Tag
    )
{
    UNREFERENCED_PARAMETER(MiniClassDeviceContext);
    *Tag = 0x4C494D45; // "LIME"
    return STATUS_SUCCESS;
}

static NTSTATUS
EvtMiniQueryInformation(
    _In_ PVOID MiniClassDeviceContext,
    _In_ ULONG InformationClass,
    _Inout_ PVOID Buffer,
    _In_ ULONG BufferSize,
    _Out_ PULONG ReturnedSize
    )
{
    UNREFERENCED_PARAMETER(MiniClassDeviceContext);
    UNREFERENCED_PARAMETER(Buffer);
    UNREFERENCED_PARAMETER(BufferSize);
    UNREFERENCED_PARAMETER(ReturnedSize);

    switch (InformationClass) {
    case BatteryStaticData:
    {
        BATTERY_QUERY_INFORMATION *q = (BATTERY_QUERY_INFORMATION *)Buffer;
        if (q->InformationLevel == BatteryStaticData) {
            // Static data is provided via _BIF in ACPI; return success so
            // the class driver uses the ACPI values.
            return STATUS_SUCCESS;
        }
        return STATUS_NOT_SUPPORTED;
    }
    default:
        return STATUS_NOT_SUPPORTED;
    }
}

static NTSTATUS
EvtMiniQueryStatistics(
    _In_ PVOID MiniClassDeviceContext,
    _In_ PBATTERY_QUERY_INFORMATION Query,
    _Out_ PBATTERY_STATISTICS Statistics
    )
{
    PLIME_BATTERY_CTX ctx = (PLIME_BATTERY_CTX)MiniClassDeviceContext;

    ULONG mv = LimeBatteryHwVoltageMv(ctx);
    BOOLEAN isChgCurrent = FALSE;
    LONG ma = LimeBatteryHwCurrentMa(ctx, &isChgCurrent);

    // IR compensation: R_int ~ 60 mOhm, clamp 400 mV
    ULONG ocvMv = mv;
    if (mv > 0) {
        ULONG irMv = (ULONG)(((ULONGLONG)ma * LIME_BATT_RINT_MOHM) / 1000ULL);
        if (irMv > 400) {
            irMv = 400;
        }
        if (isChgCurrent) {
            ocvMv = (mv > irMv) ? (mv - irMv) : mv;
        } else {
            ocvMv = mv + irMv;
        }
    }

    ULONG socTenths = (mv > 0) ? LimeBatteryHwSocTenths(ctx, ocvMv) : 0;
    ULONG remMwh = (LIME_BATT_FCC_MWH * socTenths) / 1000;
    ULONG rateMw = 0;
    if (mv > 0) {
        rateMw = (ULONG)(((ULONGLONG)ma * mv) / 1000ULL);
    }

    // Charge state from SMB5 CHGR_STATUS1[2:0] + USBIN
    ULONG chgr = 0xFFFFFFFF, usbin = 0xFFFFFFFF;
    if (ctx->ApCH < 512) {
        chgr = LimeBatteryHwRead32(ctx, ctx->ApCH, CHGR_STATUS1, 1);
    }
    if (ctx->ApUS < 512) {
        usbin = LimeBatteryHwRead32(ctx, ctx->ApUS, USBIN_INT_RT_STS, 1);
    }
    BOOLEAN usbOnline = (usbin != 0xFFFFFFFF && (usbin & 0x10));
    ULONG state = BATTERY_DISCHARGING;
    if (chgr != 0xFFFFFFFF) {
        ULONG s = chgr & 0x07;
        if (s >= 1 && s <= 4) {
            state = BATTERY_CHARGING;
        } else if (s == 5 && usbOnline) {
            state = BATTERY_IDLE; // terminated / full on AC
        } else if (usbOnline) {
            state = (isChgCurrent && ma > 20) ? BATTERY_CHARGING : BATTERY_IDLE;
        }
    } else if (usbOnline && isChgCurrent) {
        state = BATTERY_CHARGING;
    }
    if (socTenths < 50 && state == BATTERY_DISCHARGING) {
        state |= BATTERY_CRITICAL;
    }

    Statistics->Signature = BATTERY_STATS_SIGNATURE;
    Statistics->State = state;
    Statistics->DischargingRate = (state & BATTERY_DISCHARGING) ? rateMw : 0;
    Statistics->ChargingRate = (state & BATTERY_CHARGING) ? rateMw : 0;
    Statistics->Voltage = mv;
    Statistics->Capacity = remMwh;
    Statistics->FullChargedCapacity = LIME_BATT_FCC_MWH;
    Statistics->DesignCapacity = LIME_BATT_DESIGN_MWH;

    UNREFERENCED_PARAMETER(Query);
    return STATUS_SUCCESS;
}

static NTSTATUS
EvtMiniSetChargeInformation(
    _In_ PVOID MiniClassDeviceContext,
    _In_ PBATTERY_SET_CHARGE_INFORMATION ChargeInfo
    )
{
    UNREFERENCED_PARAMETER(MiniClassDeviceContext);
    UNREFERENCED_PARAMETER(ChargeInfo);
    return STATUS_SUCCESS;
}

static NTSTATUS
EvtMiniSetDischargeInformation(
    _In_ PVOID MiniClassDeviceContext,
    _In_ PBATTERY_SET_DISCHARGE_INFORMATION DischargeInfo
    )
{
    UNREFERENCED_PARAMETER(MiniClassDeviceContext);
    UNREFERENCED_PARAMETER(DischargeInfo);
    return STATUS_SUCCESS;
}

static VOID
EvtDevicePrepareHardware(
    _In_ WDFDEVICE Device,
    _In_ WDFDEVICE_CONTEXT_TYPE_INFO *ContextTypeInfo,
    _In_ WDFCMRESLIST RawResources,
    _In_ WDFCMRESLIST CookedResources
    )
{
    UNREFERENCED_PARAMETER(ContextTypeInfo);
    UNREFERENCED_PARAMETER(CookedResources);
    PLIME_BATTERY_CTX ctx = LimeBatteryGetContext(Device);

    // Map SPMI arbiter (0x01C40000). If ACPI provides no _CRS memory, fall
    // back to the fixed SM6115 base.
    ULONG count = WdfCmResourceListGetCount(RawResources);
    PHYSICAL_ADDRESS phys = { 0 };
    ULONG len = 0x10000;
    for (ULONG i = 0; i < count; i++) {
        PCM_PARTIAL_RESOURCE_DESCRIPTOR d =
            WdfCmResourceListGetDescriptor(RawResources, i);
        if (d->Type == CmResourceTypeMemory) {
            phys = d->u.Memory.Start;
            len = d->u.Memory.Length;
            break;
        }
    }
    if (phys.QuadPart == 0) {
        phys.QuadPart = LIME_SPMI_BASE;
    }
    ctx->SpmiLength = len;
    ctx->SpmiMapped = MmMapIoSpace(phys, len, MmNonCached);
    if (ctx->SpmiMapped != NULL) {
        LimeBatteryHwInit(ctx);
    }

    // 2 s poll timer
    WDF_TIMER_CONFIG tcfg;
    WDF_TIMER_CONFIG_INIT_PERIODIC(&tcfg, EvtPollTimer, WDF_NO_CALLBACK_CONTEXT);
    WDF_OBJECT_ATTRIBUTES tattr;
    WDF_OBJECT_ATTRIBUTES_INIT(&tattr);
    tattr.ParentObject = Device;
    WDFTIMER timer;
    if (NT_SUCCESS(WdfTimerCreate(&tcfg, &tattr, &timer))) {
        ctx->PollTimer = timer;
        WdfTimerStart(timer, WDF_RELATIVE_TIME(-20000000)); // 2 s
    }
}

static VOID
EvtDeviceReleaseHardware(
    _In_ WDFDEVICE Device,
    _In_ WDFCMRESLIST Resources
    )
{
    UNREFERENCED_PARAMETER(Resources);
    PLIME_BATTERY_CTX ctx = LimeBatteryGetContext(Device);
    if (ctx->PollTimer != NULL) {
        WdfTimerStop(ctx->PollTimer);
    }
    if (ctx->SpmiMapped != NULL) {
        MmUnmapIoSpace(ctx->SpmiMapped, ctx->SpmiLength);
        ctx->SpmiMapped = NULL;
    }
}

static VOID
EvtDriverDeviceAdd(
    _In_ WDFDRIVER Driver,
    _In_ PWDFDEVICE_INIT DeviceInit
    )
{
    UNREFERENCED_PARAMETER(Driver);
    WDF_OBJECT_ATTRIBUTES attr;
    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&attr, LIME_BATTERY_CTX);
    WDF_PNPPOWER_EVENT_CALLBACKS pnp;
    WDF_PNPPOWER_EVENT_CALLBACKS_INIT(&pnp);
    pnp.EvtDevicePrepareHardware = EvtDevicePrepareHardware;
    pnp.EvtDeviceReleaseHardware = EvtDeviceReleaseHardware;
    attr.PnPPowerEventCallbacks = pnp;

    WDFDEVICE device;
    if (!NT_SUCCESS(WdfDeviceCreate(&DeviceInit, &attr, &device))) {
        return;
    }
    PLIME_BATTERY_CTX ctx = LimeBatteryGetContext(device);
    ctx->Device = device;

    // Register battc miniclass
    BATTERY_MINICLASS_FUNCTIONS funcs;
    RtlZeroMemory(&funcs, sizeof(funcs));
    funcs.Version = BATTERY_MINICLASS_VERSION;
    funcs.MiniClassDeviceContextSize = sizeof(LIME_BATTERY_CTX);
    funcs.MiniClassSetInformation = EvtMiniQueryInformation;
    funcs.MiniClassQueryStatistics = EvtMiniQueryStatistics;
    funcs.MiniClassSetChargeInformation = EvtMiniSetChargeInformation;
    funcs.MiniClassSetDischargeInformation = EvtMiniSetDischargeInformation;
    funcs.MiniClassQueryTag = EvtMiniQueryTag;

    BATTERY_MINICLASS_DEVICE_INIT miniclassInit;
    BATTERY_MINICLASS_DEVICE_INIT_INIT(&miniclassInit, device, &funcs);
    BatteryMiniClassDeviceInit(&miniclassInit);
}

NTSTATUS
DriverEntry(
    _In_ PDRIVER_OBJECT DriverObject,
    _In_ PUNICODE_STRING RegistryPath
    )
{
    WDF_DRIVER_CONFIG cfg;
    WDF_DRIVER_CONFIG_INIT(&cfg, EvtDriverDeviceAdd);
    return WdfDriverCreate(DriverObject, RegistryPath, &cfg, WDF_NO_OBJECT_ATTRIBUTES);
}
