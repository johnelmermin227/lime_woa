/*
 * ssdt-touch.asl — expose the NT36672A touch controller to Windows.
 *
 * Compiled and shipped by the UEFI firmware (Silicium-ACPI), NOT by Windows.
 * Add this table to the lime ACPI table list in the UEFI repo
 * (Silicium-ACPI/Platforms/Xiaomi, AcpiTables.inf for lime).
 *
 * All paths/pins marked TODO MUST be taken from the stock Android ACPI dump
 * (/sys/firmware/acpi/tables on a rooted Linux boot) or from the device's
 * DTB (Resources/DTBs/lime.dts) — do not guess.
 */
DefinitionBlock ("", "SSDT", 2, "LIME", "TOUCH", 0x00000001)
{
    // TODO: confirm the SPI controller device the panel is on
    // (check lime.dts / stock DSDT for the node with novatek,nvt-ts).
    External (\_SB.SPI5, DeviceObj)

    Scope (\_SB.SPI5)
    {
        Device (TSC0)
        {
            Name (_HID, "NOV36672")   // matches NvtNt36672a.inf
            Name (_UID, 1)
            Name (_CID, "PNP0C50")    // generic HID-ish fallback id

            Method (_CRS, 0, NotSerialized)
            {
                Name (SBUF, ResourceTemplate ()
                {
                    // SPI connection: 16-bit addressing? mode? clock — all TODO
                    // from the panel datasheet / Linux dts.
                    SpiSerialBus (0x0000,
                        PolarityLow, FourWireMode, 8,
                        ControllerInitiated, 10000000,
                        ClockPolarityLow, ClockPhaseFirst,
                        "\\_SB.SPI5", 0x00, ResourceConsumer, ,
                        RawDataBuffer () { 0x00 })

                    // Touch IRQ (GPIO from the SoC TLMM) — TODO: pin number
                    // from lime.dts (novatek,irq-gpio / interrupts).
                    GpioInt (Level, ActiveLow, ExclusiveAndWake, PullNone, 0x0000,
                        "\\_SB.GIO0", 0x00, ResourceConsumer, ,
                        ) { 65 }   // TODO: real IRQ GPIO index

                    // Reset GPIO — TODO: pin from lime.dts (novatek,reset-gpio).
                    GpioIo (Exclusive, PullNone, 0x0000, 0x0000,
                        IoRestriction_None, "\\_SB.GIO0", 0x00,
                        ResourceConsumer, , ) { 102 }   // TODO: real RST GPIO
                })
                Return (SBUF)
            }

            // Power resources / reset sequencing for the panel+touch combo.
            // TODO: _PS0/_PS3 hooks mirroring the Linux driver's
            // regulator + reset-gpio sequence (vdd/avdd rails, reset pulse).
            Method (_PS0, 0, NotSerialized) { /* TODO */ }
            Method (_PS3, 0, NotSerialized) { /* TODO */ }
        }
    }
}
