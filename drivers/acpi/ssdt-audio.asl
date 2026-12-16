/*
 * Xiaomi Redmi 9T (lime, Qualcomm SM6115 / Snapdragon 662)
 * Custom ACPI SSDT: LPASS / WCD9375 Codec & WSA8815 Analog Speaker Amp
 *
 * Verified against Resources/DTBs/lime.dts and HJD-Dev365/lime-mainline:
 *   - ADSP PAS 1: 0x53800000/0x2200000 (reserved in MemoryMapLib.c), wdog GSIV 314,
 *     smp2p-adsp GSIV 311 (classic QDSP6/APR, not AudioReach/GPR)
 *   - LPASS macros & SoundWire controllers:
 *       rx-macro      0x0A600000 / 0x1000
 *       swr1 (RX)     0x0A610000 / 0x2000, GSIV 329 (SPI 0x129 + 32)
 *       tx-macro      0x0A620000 / 0x1000
 *       lpass_audiocc 0x0A6A9000 / 0x1000
 *       va-macro      0x0A730000 / 0x1000
 *       swr0 (TX)     0x0A740000 / 0x2000, GSIV 328 (SPI 296 + 32)
 *       lpasscc       0x0A7EC000 / 0x1000
 *   - WCD9375 reset: GPIO 92 (WEST), SDW 0,4 (RX) / 0,3 (TX)
 *   - WSA8815 analog amp: QUP0 SE1 I2C1 (0x04A84000/0x4000, GSIV 360),
 *     7-bit addresses 0x07 (digital) / 0x22 (analog), powerdown GPIO 106 (SOUTH)
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 */

DefinitionBlock ("", "SSDT", 2, "LIME  ", "LIMEAUD0", 0x00000002)
{
    Scope (\_SB)
    {
        Device (LMA0)
        {
            Name (_HID, "LIME0006")
            Name (_UID, 0)
            Name (_DDN, "Qualcomm SM6115 LPASS / WCD9375 Audio (Redmi 9T)")

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x0A600000, 0x00001000) // rx-macro
                Memory32Fixed (ReadWrite, 0x0A610000, 0x00002000) // swr1 (RX)
                Memory32Fixed (ReadWrite, 0x0A620000, 0x00001000) // tx-macro
                Memory32Fixed (ReadWrite, 0x0A6A9000, 0x00001000) // lpass_audiocc
                Memory32Fixed (ReadWrite, 0x0A730000, 0x00001000) // va-macro
                Memory32Fixed (ReadWrite, 0x0A740000, 0x00002000) // swr0 (TX)
                Memory32Fixed (ReadWrite, 0x0A7EC000, 0x00001000) // lpasscc
                Memory32Fixed (ReadWrite, 0x04A84000, 0x00004000) // QUP0 SE1 I2C1 (WSA8815)

                // swr1 (329), swr0 (328), QUP0 SE1 I2C1 (360), ADSP wdog (314), smp2p-adsp (311)
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , )
                {
                    329, 328, 360, 314, 311
                }
            })

            Name (_DSD, Package ()
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
                Package ()
                {
                    Package () { "compatible", "qcom,sm6115-sndcard" },
                    Package () { "adsp-pas-id", 1 },
                    Package () { "adsp-base", 0x53800000 },
                    Package () { "adsp-size", 0x02200000 },
                    Package () { "wcd-reset-gpio", 92 },
                    Package () { "wsa-pd-gpio", 106 },
                    Package () { "wsa-i2c-dig", 0x07 },
                    Package () { "wsa-i2c-ana", 0x22 },
                    Package () { "ipc-protocol", "apr" }
                }
            })
        }
    }
}
