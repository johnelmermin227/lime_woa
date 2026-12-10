/*
 * ssdt-gpu.asl — expose the Adreno 610 GPU to Windows ("GPU0").
 *
 * The WDDM KMD (LimeGpuW) is primarily root-enumerated (devcon Root\LimeGpuW),
 * but an ACPI GPU node gives dxgkrnl a POST-capable adapter and a stable place
 * for resources — the same direction topaz-woa documents for its display path.
 * Verify the exact contract against topaz-woa's TopazGpuW INF when porting.
 *
 * Addresses below are from Resources/DTBs/lime.dts (verified).
 */
DefinitionBlock ("", "SSDT", 2, "LIME", "GPU0", 0x00000001)
{
    External (\_SB, DeviceObj)

    Scope (\_SB)
    {
        Device (GPU0)
        {
            Name (_HID, "QCOM083A")   // TODO: pick the HID your INF matches on
            Name (_UID, 0)
            Name (_CID, "ACPI\QCOM083A")

            Method (_CRS, 0, NotSerialized)
            {
                Name (GBUF, ResourceTemplate ()
                {
                    // kgsl-3d0 registers (lime.dts: 0x5900000, 0x90000)
                    Memory32Fixed (ReadWrite, 0x5900000, 0x00090000)
                    // cx_dbgc (0x5961000, 0x800)
                    Memory32Fixed (ReadWrite, 0x5961000, 0x00000800)
                    // GPU IRQ: SPI 0xB1 (177), level high  (lime.dts)
                    // TODO: GicInt format per your GICv3 ASL conventions
                    // Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) { 177 }
                })
                Return (GBUF)
            }

            // The GPU power/clock bring-up is done by the KMD (GDSCs, PLL),
            // NOT by ACPI. _PS0/_PS3 intentionally absent — do not let
            // Windows touch GPU power before the KMD owns it.
        }
    }
}
