/*
 * ssdt-buses.asl - SoC bus controllers used by the custom lime SSDTs
 * ------------------------------------------------------------------
 * Hardware facts come from Resources/DTBs/lime.dts. ACPI GSI = DT SPI + 32.
 *
 *   GIO0  TLMM,                MMIO 0x00400000 + 0x00C00000, IRQ 259
 *   SPI2  QUPv3 SE2 (SPI),     MMIO 0x04A88000 + 0x00004000, IRQ 361
 *   I2C1  QUPv3 SE1 (I2C),     MMIO 0x04A84000 + 0x00004000, IRQ 360
 *   UAR3  QUPv3 SE3 (BT UART), MMIO 0x04A8C000 + 0x00004000, IRQ 362
 *   SPMI  PMIC arbiter,        MMIO 0x01C40000 + windows, IRQ 215
 *
 * HIDs follow the Qualcomm WOA convention already used by the bundled
 * SpbCx drivers: QCOM050D GPIO, QCOM0A0E SPI, QCOM0A10 I2C, QCOM0A16 UART,
 * QCOM0A0B SPMI. _UID is the QUP serial-engine index where applicable.
 *
 * LOAD ORDER: this table must load before every child table.
 */
DefinitionBlock ("", "SSDT", 2, "LIME", "BUSES", 2)
{
    External (\_SB.SSDE, DeviceObj)

    Scope (\_SB)
    {
        Device (GIO0)
        {
            Name (_HID, "QCOM050D")
            Name (_CID, "QCOMFFE3")
            Name (_UID, 0)
            Name (_STR, Unicode ("Qualcomm TLMM GPIO controller"))
            Name (_CCA, Zero)

            Method (_CRS, 0, NotSerialized)
            {
                Return (ResourceTemplate ()
                {
                    Memory32Fixed (ReadWrite, 0x00400000, 0x00C00000)
                    Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, ,, ) { 259 }
                })
            }
        }

        Device (SPI2)
        {
            Name (_HID, "QCOM0A0E")
            Name (_UID, 2)
            Name (_STR, Unicode ("QUPv3 serial engine 2 - SPI"))
            Name (_CCA, Zero)

            Method (_CRS, 0, NotSerialized)
            {
                Return (ResourceTemplate ()
                {
                    Memory32Fixed (ReadWrite, 0x04A88000, 0x00004000)
                    Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, ) { 361 }
                })
            }
        }

        Device (I2C1)
        {
            Name (_HID, "QCOM0A10")
            Name (_UID, 1)
            Name (_STR, Unicode ("QUPv3 serial engine 1 - I2C"))
            Name (_CCA, Zero)

            Method (_CRS, 0, NotSerialized)
            {
                Return (ResourceTemplate ()
                {
                    Memory32Fixed (ReadWrite, 0x04A84000, 0x00004000)
                    Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, ) { 360 }
                })
            }
        }

        /* ACPI names are max 4 characters; UAR3 is QUP serial engine 3. */
        Device (UAR3)
        {
            Name (_HID, "QCOM0A16")
            Name (_UID, 3)
            Name (_STR, Unicode ("QUPv3 serial engine 3 - Bluetooth UART"))
            Name (_CCA, Zero)

            Method (_CRS, 0, NotSerialized)
            {
                Return (ResourceTemplate ()
                {
                    Memory32Fixed (ReadWrite, 0x04A8C000, 0x00004000)
                    Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, ) { 362 }
                })
            }
        }

        Device (SPMI)
        {
            Name (_HID, "QCOM0A0B")
            Name (_CID, "PNP0CA2")
            Name (_UID, 1)
            Name (_STR, Unicode ("Qualcomm SPMI PMIC arbiter"))
            Name (_CCA, Zero)

            Method (_CRS, 0, NotSerialized)
            {
                Return (ResourceTemplate ()
                {
                    Memory32Fixed (ReadWrite, 0x01C40000, 0x00001100) // core
                    Memory32Fixed (ReadWrite, 0x01E00000, 0x02000000) // channels
                    Memory32Fixed (ReadWrite, 0x03E00000, 0x00100000) // observer
                    Memory32Fixed (ReadWrite, 0x03F00000, 0x000A0000) // interrupt
                    Memory32Fixed (ReadWrite, 0x01C0A000, 0x00026000) // config
                    Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, ) { 215 }
                })
            }
        }
    }

    /* Hide the upstream placeholder that otherwise shows as unknown. */
    Scope (\_SB.SSDE)
    {
        Name (_STA, 0x0000)
    }
}
