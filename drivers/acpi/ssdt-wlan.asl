/*
 * Xiaomi Redmi 9T (lime, Qualcomm SM6115 / Snapdragon 662)
 * Custom ACPI SSDT: Qualcomm WCN3990 Wi-Fi (SNOC) & Bluetooth (GENI UART3)
 *
 * Verified against Resources/DTBs/lime.dts and HJD-Dev365/lime-mainline:
 *   - Wi-Fi (LMW0 / WCN3990 SNOC): 0x0C800000, size 0x800000,
 *     12 Copy Engine IRQs GIC SPI 0x166..0x171 (GSIV 390..401),
 *     MSA 0x51900000/0x100000, MPSS PAS 4 (0x4AB00000/0x6900000), IOMMU SID 0x1A0.
 *   - Bluetooth (LMBT / WCN3990 UART): QUP0 SE3 0x04A8C000, size 0x4000,
 *     GIC SPI 0x14A (GSIV 362), 4-wire qup3 GPIO 8..11 (EAST), BT_EN GPIO 87 (EAST),
 *     SOC 0x40070120, ROM 0x00000102 (runs without rejected crbtfw*.tlv patches).
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 */

DefinitionBlock ("", "SSDT", 2, "LIME  ", "LIMEWLAN", 0x00000002)
{
    Scope (\_SB)
    {
        Device (LMW0)
        {
            Name (_HID, "LIME0004")
            Name (_UID, 0)
            Name (_DDN, "Qualcomm WCN3990 SNOC Wi-Fi (SM6115, Redmi 9T)")

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                // WCN3990 / ICNSS SNOC MMIO (8 MB)
                Memory32Fixed (ReadWrite, 0x0C800000, 0x00800000)

                // Copy Engine IRQs CE0..CE11: GIC SPI 0x166..0x171 (358..369) + 32
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , )
                {
                    390, 391, 392, 393, 394, 395, 396, 397, 398, 399, 400, 401
                }
            })

            Name (_DSD, Package ()
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
                Package ()
                {
                    Package () { "compatible", "qcom,wcn3990-wifi" },
                    Package () { "msa-base", 0x51900000 },
                    Package () { "msa-size", 0x00100000 },
                    Package () { "mpss-base", 0x4AB00000 },
                    Package () { "mpss-size", 0x06900000 },
                    Package () { "mpss-pas-id", 4 },
                    Package () { "iommu-sid", 0x01A0 }
                }
            })
        }

        Device (LMBT)
        {
            Name (_HID, "LIME0005")
            Name (_UID, 0)
            Name (_DDN, "Qualcomm WCN3990 Bluetooth UART (SM6115, Redmi 9T)")

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                // QUPv3 wrap0 Serial Engine 3 (GENI UART3)
                Memory32Fixed (ReadWrite, 0x04A8C000, 0x00004000)

                // QUP0 SE3 interrupt: GIC SPI 0x14A (330) + 32 = GSIV 362
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , )
                {
                    362
                }
            })

            Name (_DSD, Package ()
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
                Package ()
                {
                    Package () { "compatible", "qcom,wcn3990-bt" },
                    Package () { "enable-gpio", 87 },
                    Package () { "init-speed", 115200 },
                    Package () { "max-speed", 3000000 },
                    Package () { "soc-id", 0x40070120 },
                    Package () { "rom-version", 0x00000102 },
                    Package () { "skip-tlv-patch", 1 }
                }
            })
        }
    }
}
