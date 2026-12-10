# Battery + charging (lime)

Two-part plan: get **charge % into Windows** first (ACPI Control Method
Battery), then charging control / Type-C roles (custom KMDF).

## What topaz-woa does

[`TopazBattery`](https://github.com/MakrSas/topaz-woa/tree/main/drivers/TopazBattery)
is a custom KMDF driver for a **bq25890-class charger over I2C** (charge pump,
PPS requests, Type-C role/hot-swap handling) — v0.12+ sequences the charger IC
carefully. That charger hardware is topaz-specific; lime uses an integrated
**PM6125 PMIC** charger/fuel gauge on **SPMI** (confirmed in `lime.dts`:
`pm6125_s1…s8`, LDOs). So the *driver pattern* transfers, the *registers* don't.

## Stage A — ACPI Control Method Battery (days)

The proven path on this SoC family: the j606f port (Lenovo Tab P11, SM6115,
copy of limePkg) got **98–100 % battery readings with SPMI access implemented
in AML** ("батарея по SPMI в AML"). Windows' inbox `cmbatt.sys` then shows the
battery with zero custom driver code.

1. Find the fuel gauge / charger nodes in `lime.dts`:
   ```bash
   grep -i 'qcom,fg\|qcom,batt\|qpnp-smb\|qgadc\|smb' Resources/DTBs/lime.dts
   ```
   Record the SPMI PPIDs for: battery voltage, current, capacity %, charge
   status, temperature.
2. Write an SSDT with a `PNP0C0A` control-method battery: `_BIF` (static info),
   `_BST` (status: rate/voltage/capacity), `_BTP` (trip point) — template in
   [`../acpi/ssdt-battery.asl`](../acpi/ssdt-battery.asl).
3. Implement the field reads as AML over the PMIC's SPMI space (the j606f
   SSDTs are the working reference — same PMIC generation).
4. Ship it from the UEFI (Silicium-ACPI lime tables), verify `cmbatt` loads.

## Stage B — charging control + Type-C (weeks)

ACPI CM battery is read-only. For charge on/off, current limits, and Type-C
roles (host mode, dock/charger hot-swap), follow the topaz model:

* custom KMDF driver (port `TopazBattery`'s structure: device interface,
  `C:\lime\*.log`, guard files)
* replace the bq2589x I2C access with **PM6125 SPMI charger registers**
  (SMB charger peripheral — Linux `qpnp-smb5`/`smb-lib.c` register map is the
  reference)
* PPS/PD: lime's Type-C controller (check `lime.dts` for `rt1711h`/`fusb302`/
  `typec` nodes) decides PD; topaz talks to its PD controller over I2C — same
  pattern if lime has a separate PD chip.

## Gotchas (from topaz's battery work)

* Charger writes while an external supply is present can be refused by the
  chip — read the status register first.
* Start sequences matter: e.g. topaz must turn the main charger **off** before
  requesting PPS from the adapter, or the adapter current-limits and the pump
  never starts.
* Windows Modern Standby/CX levels interact with charging current — vote last.

## Deliverables

- [ ] `ssdt-battery.asl` filled with lime's SPMI reads → battery % in Windows
- [ ] `LimeBattery` KMDF driver (charge control + Type-C), modeled on TopazBattery
- [ ] Notes in `STATUS.md` (calibration, % vs Android, thermal behavior)
