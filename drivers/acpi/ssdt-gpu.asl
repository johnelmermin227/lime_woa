/*
 * Xiaomi Redmi 9T (lime, Qualcomm SM6115 / Snapdragon 662)
 * Custom ACPI SSDT: Qualcomm Adreno 610 GPU
 *
 * Verified against Resources/DTBs/lime.dts and Linux sm6115.dtsi:
 *   - kgsl-3d0:    0x05900000, size 0x40000
 *   - cx_dbgc:     0x05961000, size 0x1000 (0x800 in DT, page-aligned)
 *   - gmu_wrapper: 0x0596A000, size 0x26000 (trimmed below gpucc at 0x05990000)
 *   - gpucc:       0x05990000, size 0x9000
 *   - cx_mem:      0x0599E000, size 0x1000
 *   - kgsl-smmu:   0x059A0000, size 0x10000
 *   - GPU IRQ:     GIC SPI 0xB1 (177) + 32 = GSIV 209 (0xD1)
 *   - Zap region:  0x55A15000, size 0x2000 (PAS ID 13, reserved in MemoryMapLib.c)
 *   - Chip ID:     0x06010000 (SM6115 A610.0), highest-bank-bit 14, max OPP 950 MHz
 *
 * Note: _CID is intentionally omitted so Windows Update will not bind an
 * incompatible OEM qcdxkm driver package. \_SB.GPUE can be patched to 0 (or
 * the NVRAM variable LimeDisableGpu set to 1) to stay on UEFI GOP display.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 */

DefinitionBlock ("", "SSDT", 2, "LIME  ", "LIMEGPU0", 0x00000002)
{
    Scope (\_SB)
    {
        // Runtime enable flag checked by GPU0._STA (1 = enabled, 0 = hidden)
        Name (GPUE, 1)

        Device (GPU0)
        {
            Name (_HID, "LIME0003")
            Name (_UID, 0)
            Name (_DDN, "Qualcomm Adreno 610 GPU (SM6115, Redmi 9T)")

            Method (_STA, 0, NotSerialized)
            {
                If (LEqual (\_SB.GPUE, 0))
                {
                    Return (0x00)
                }
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                // Non-overlapping page-aligned Adreno 610 MMIO regions
                Memory32Fixed (ReadWrite, 0x05900000, 0x00040000) // kgsl-3d0
                Memory32Fixed (ReadWrite, 0x05961000, 0x00001000) // cx_dbgc
                Memory32Fixed (ReadWrite, 0x0596A000, 0x00026000) // gmu_wrapper (before gpucc)
                Memory32Fixed (ReadWrite, 0x05990000, 0x00009000) // gpucc
                Memory32Fixed (ReadWrite, 0x0599E000, 0x00001000) // cx_mem
                Memory32Fixed (ReadWrite, 0x059A0000, 0x00010000) // kgsl-smmu

                // GPU IRQ: GIC SPI 0xB1 (177) + 32 = GSIV 209 (0xD1)
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, , , )
                {
                    209
                }
            })

            Name (_DSD, Package ()
            {
                ToUUID ("daffd814-6eba-4d8c-8a91-bc9bbf4aa301"),
                Package ()
                {
                    Package () { "compatible", "qcom,adreno-610.0" },
                    Package () { "chip-id", 0x06010000 },
                    Package () { "gmem-size", 0x00021000 },
                    Package () { "highest-bank-bit", 14 },
                    Package () { "zap-base", 0x55A15000 },
                    Package () { "zap-size", 0x00002000 },
                    Package () { "zap-pas-id", 13 },
                    Package () { "max-freq-mhz", 950 },
                    Package () { "fb-base", 0x5C000000 },
                    Package () { "fb-size", 0x01000000 },
                    Package () { "fb-width", 1080 },
                    Package () { "fb-height", 2340 }
                }
            })
        }
    }
}
