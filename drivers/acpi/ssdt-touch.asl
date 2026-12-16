/*
 * Xiaomi Redmi 9T (lime, Qualcomm SM6115 / Snapdragon 662)
 * Custom ACPI SSDT: Novatek NT36672A SPI Touch Controller
 *
 * Verified against Resources/DTBs/lime.dts and HJD-Dev365/lime-mainline:
 *   - QUP0 SE2 (GENI SPI): 0x04A88000, size 0x4000, GIC SPI 0x149 (GSIV 361)
 *   - TLMM pins (mapped directly by LimeTouch, not claimed in _CRS because TLMM/GCC
 *     are shared across subsystems):
 *       WEST:  GPIO 6/7/71/80 (qup2 func 1), GPIO 93 (touch IRQ, rising, pull-up)
 *       SOUTH: GPIO 103 (touch RESET, active low)
 *   - Panel: 1080x2340, 10-finger multitouch (Tianma NT36672A / Xinli NT36672D)
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 */

DefinitionBlock ("", "SSDT", 2, "LIME  ", "LIMETUCH", 0x00000002)
{
    Scope (\_SB)
    {
        Device (LMT0)
        {
            Name (_HID, "LIME0001")
            Name (_UID, 0)
            Name (_DDN, "Novatek NT36672A SPI Touch Controller (Redmi 9T)")
            Name (_DEP, Package () {})

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                // QUPv3 wrap0 Serial Engine 2 (GENI SPI)
                Memory32Fixed (ReadWrite, 0x04A88000, 0x00004000)

                // QUP0 SE2 interrupt: GIC SPI 0x149 (329) + 32 = GSIV 361
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , )
                {
                    361
                }
            })

            Name (_DSD, Package ()
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
                Package ()
                {
                    Package () { "compatible", "novatek,NVT-ts-spi" },
                    Package () { "panel-width", 1080 },
                    Package () { "panel-height", 2340 },
                    Package () { "max-contacts", 10 },
                    Package () { "spi-max-frequency", 9600000 },
                    Package () { "spi-cs-clk-delay", 200 },
                    Package () { "spi-chip-select", 0 },
                    Package () { "irq-gpio", 93 },
                    Package () { "reset-gpio", 103 }
                }
            })
        }
    }
}
