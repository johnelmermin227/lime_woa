/*
 * ssdt-audio.asl — expose the WCD9375 SoundWire codec (and speaker amp).
 *
 * Nothing in Windows binds to these nodes until the Qualcomm audio stack
 * (Stage 2 of drivers/audio/README.md) is in place; the table exists so the
 * hardware inventory is stable and driver work can start.
 *
 * Everything here is a placeholder shaped like Qualcomm's own audio SSDTs
 * (see the reference driver packages for how official devices name them).
 */
DefinitionBlock ("", "SSDT", 2, "LIME", "AUD", 0x00000001)
{
    // SoundWire (SWIM) controller lives in LPASS. TODO: find the real
    // controller scope in the stock DSDT (names like \_SB.AUDD / SWC0).
    External (\_SB, DeviceObj)

    Scope (\_SB)
    {
        // WCD9375 codec on SoundWire address 0x01/0x02 (TODO: real SW addr).
        Device (WCD0)
        {
            Name (_HID, "WCD9375")    // TODO: HID/ID expected by the codec driver
            Name (_UID, 1)

            Method (_CRS, 0, NotSerialized)
            {
                Name (ABUF, ResourceTemplate ()
                {
                    // TODO: SoundWire connection resource (vendor descriptor
                    // used by the Qualcomm bus driver) + IRQ.
                })
                Return (ABUF)
            }
        }

        // Speaker amp (likely WSA881x on SoundWire too) — TODO: confirm and
        // add its own node; the codec driver expects it for speaker routing.
        // Device (WSA0) { Name (_HID, "WSA881X") ... }
    }
}
