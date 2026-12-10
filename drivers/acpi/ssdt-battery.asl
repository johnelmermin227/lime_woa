/*
 * ssdt-battery.asl — Control Method Battery for lime (stage A, see
 * drivers/battery/README.md).
 *
 * Windows' inbox cmbatt.sys binds to PNP0C0A and polls _BIF/_BST/_BTP.
 * The field reads go through OperationRegions over the PM6125 SPMI space —
 * the j606f port (same SoC family) proved this pattern with real readings.
 *
 * Everything marked TODO must come from lime.dts / Linux qpnp-smb5 + FG
 * register maps (grep 'qcom,fg|qcom,batt|qpnp-smb' in Resources/DTBs/lime.dts).
 */
DefinitionBlock ("", "SSDT", 2, "LIME", "BATT", 0x00000001)
{
    External (\_SB, DeviceObj)

    Scope (\_SB)
    {
        Device (BAT0)
        {
            Name (_HID, "PNP0C0A")    // Control Method Battery
            Name (_UID, 1)

            // TODO: SPMI OperationRegion for the PM6125 FG/charger regs.
            // OperationRegion (SPMI, GenericSerialBus, ...)
            //   — or the vendor SPMI address form used in the j606f SSDTs.

            // Static battery info
            Method (_BIF, 0, NotSerialized)
            {
                // Package: PowerUnit(0=mAh), DesignCapacity, LastFullCharge,
                // BatteryTechnology, DesignVoltage, DesignCapacityOfWarning,
                // DesignCapacityOfLow, Granularity1..4, ModelNumber,
                // SerialNumber, BatteryType, OEMInfo
                Return (Package () {
                    0x00000000,      // mAh
                    0x00001770,      // TODO: design capacity (6000 mAh guess)
                    0x00001770,      // TODO: last full charge (read FG)
                    0x00000001,
                    0x00000DFC,      // TODO: design voltage (3580 mV guess)
                    0x000005DC,
                    0x000002EE,
                    0x00000064, 0x00000064, 0x00000064, 0x00000064,
                    "lime", "0", "LiP", "Xiaomi"
                })
            }

            // Battery status: rate (mA), voltage (mV), remaining capacity (mAh)
            Method (_BST, 0, NotSerialized)
            {
                // TODO: read FG registers over SPMI and fill the package.
                // Byte 0: 0=discharging 1=charging 2=critical 3=? (bit flags)
                Return (Package () {
                    0x00000001,      // TODO: status
                    0x000003E8,      // TODO: rate (1000 mA guess)
                    0x00001388,      // TODO: remaining capacity
                    0x00000DFC       // TODO: present voltage
                })
            }

            // Trip point (notify 0x80 when capacity crosses it)
            Method (_BTP, 1, NotSerialized)
            {
                // TODO: program the FG's SOC alarm register.
            }

            // Notify helper — call from a timer/IRQ when charge state changes.
            // Notify (BAT0, 0x80)  // capacity changed
            // Notify (BAT0, 0x81)  // info changed
        }
    }
}
