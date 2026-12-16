/*
 * Xiaomi Redmi 9T (lime, Qualcomm SM6115 / Snapdragon 662)
 * Custom ACPI SSDT: PMI632 Battery (BAT0) & USB AC Adapter (ADP1)
 *
 * Reads live telemetry from Qualcomm PMI632 (SPMI SID 2) via the read-only
 * SPMI PMIC Arbiter v5 observer channel (never writes to PMIC peripherals):
 *   - Arbiter core APID map: 0x01C40000 + 0x900 + 4 * apid (512 entries)
 *   - Arbiter observer (EE0): 0x03E00000 + 0x80 * apid
 *   - PMI632 peripherals (SID 2):
 *       0x210 CHGR   (STATUS1 at 0x06)
 *       0x212 BATIF  (INT_RT_STS at 0x10)
 *       0x213 USBIN  (INT_RT_STS at 0x10, bit 4 = USBIN_PLUGIN_RT_STS)
 *       0x248 QGAUGE (SUBTYPE 0x05, STATUS1 0x08, INT_RT_STS 0x10,
 *                     S7_PON_OCV_V 0x70, S3_GOOD_OCV_V 0x74, S2_NORMAL_AVG_V 0x80,
 *                     LAST_ADC_V 0xC0, LAST_ADC_I 0xC2)
 *
 * Capacity & OCV-to-SoC LUT come from the factory ATL 6000 mAh HV (4.45 V)
 * battery profile in Resources/DTBs/lime.dts (BN62 pack, 3.87 V nominal,
 * 5992 mAh FCC @ 25 C -> 23189 mWh, 23220 mWh design capacity).
 *
 * Driver binding:
 *   - Without LimeBattery.inf installed: Windows binds inbox cmbatt.sys via
 *     _CID "PNP0C0A" and reads live _BIF/_BST values from this SSDT.
 *   - With LimeBattery.inf installed: Windows prefers exact _HID "LIME0002"
 *     and binds LimeBattery.sys (battc miniclass) instead, preventing duplicate
 *     batteries and concurrent AML polling of QGAUGE.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 */

DefinitionBlock ("", "SSDT", 2, "LIME  ", "LIMEBATT", 0x00000002)
{
    Scope (\_SB)
    {
        Mutex (LBMX, 0)

        // Cached SPMI v5 APIDs (0xFFFF = unresolved, 0xFFFE = absent)
        Name (LBDI, 0)      // 1 once APID scan completed
        Name (APQG, 0xFFFF) // PPID 0x248 PMI632 QGAUGE
        Name (APCH, 0xFFFF) // PPID 0x210 PMI632 CHGR
        Name (APBI, 0xFFFF) // PPID 0x212 PMI632 BATIF
        Name (APUS, 0xFFFF) // PPID 0x213 PMI632 USBIN
        Name (QGIS, 152588) // QG current LSB (nA): 152588 (5A) or 305176 (10A)
        Name (LBSO, 500)    // Last valid SoC in tenths of % (0..1000)
        Name (LBSV, 0)      // 1 once a valid reading has been obtained

        // Factory ATL 6000 mAh HV (4.45 V) 25 C OCV LUT (descending mV, 18 points)
        // Extracted from Resources/DTBs/lime.dts pc-temp-v1-lut.
        Name (OCVV, Package (18)
        {
            4430, 4388, 4323, 4205, 4091, 3999,
            3897, 3848, 3815, 3777, 3711, 3698,
            3676, 3632, 3574, 3495, 3374, 3000
        })

        // Matching SoC in tenths of percent (1000 = 100.0%, 0 = 0.0%)
        Name (OCVP, Package (18)
        {
            1000, 960, 900, 800, 700, 600,
            500, 400, 300, 200, 100, 60,
            50, 40, 30, 20, 10, 0
        })

        // Read a single 32-bit MMIO register (Serialized because of dynamic OpRegion)
        Method (LBR4, 1, Serialized)
        {
            OperationRegion (RMEM, SystemMemory, Arg0, 4)
            Field (RMEM, DWordAcc, NoLock, Preserve)
            {
                RVAL, 32
            }
            Return (RVAL)
        }

        // Write a single 32-bit MMIO register
        Method (LBW4, 2, Serialized)
        {
            OperationRegion (WMEM, SystemMemory, Arg0, 4)
            Field (WMEM, DWordAcc, NoLock, Preserve)
            {
                WVAL, 32
            }
            Store (Arg1, WVAL)
        }

        // Issue a read-only SPMI v5 EXT_REG_READL on EE0 observer channel.
        // Arg0 = apid, Arg1 = reg offset (0..255), Arg2 = byte count (1..4).
        // Returns data in low bits, or 0xFFFFFFFF on error/timeout.
        // Caller must hold LBMX.
        Method (LBRO, 3, Serialized)
        {
            If (LOr (LGreaterEqual (Arg0, 512), LOr (LEqual (Arg2, 0), LGreater (Arg2, 4))))
            {
                Return (0xFFFFFFFF)
            }

            // Observer base = 0x03E00000 + apid * 0x80
            Add (0x03E00000, ShiftLeft (Arg0, 7), Local0)

            // CMD = (PMIC_ARB_OP_EXT_READL << 27) | (reg << 4) | (bc - 1)
            Or (0x08000000, ShiftLeft (And (Arg1, 0xFF), 4), Local1)
            Or (Local1, Subtract (Arg2, 1), Local1)
            LBW4 (Local0, Local1)

            // Poll STATUS (+0x08) for DONE (bit 0), up to 200 * 2 us = 400 us
            Store (0, Local2)
            While (LLess (Local2, 200))
            {
                Store (LBR4 (Add (Local0, 0x08)), Local3)
                If (And (Local3, 0x01))
                {
                    If (And (Local3, 0x0E))
                    {
                        Return (0xFFFFFFFF)
                    }
                    Store (LBR4 (Add (Local0, 0x18)), Local4)
                    If (LEqual (Arg2, 1))
                    {
                        Return (And (Local4, 0xFF))
                    }
                    If (LEqual (Arg2, 2))
                    {
                        Return (And (Local4, 0xFFFF))
                    }
                    Return (Local4)
                }
                Stall (2)
                Increment (Local2)
            }

            Return (0xFFFFFFFF)
        }

        // Scan SPMI v5 APID mapping table once to locate PMI632 battery peripherals.
        // Caller must hold LBMX.
        Method (LBSC, 0, Serialized)
        {
            If (LEqual (LBDI, 1))
            {
                Return (Zero)
            }

            Store (0xFFFE, APQG)
            Store (0xFFFE, APCH)
            Store (0xFFFE, APBI)
            Store (0xFFFE, APUS)

            Store (0, Local0)
            Store (0, Local1) // Count of matched peripherals (max 4)
            While (LAnd (LLess (Local0, 512), LLess (Local1, 4)))
            {
                Store (LBR4 (Add (0x01C40900, ShiftLeft (Local0, 2))), Local2)
                If (LNotEqual (Local2, 0))
                {
                    And (ShiftRight (Local2, 8), 0x0FFF, Local3)
                    If (LAnd (LEqual (Local3, 0x0248), LEqual (APQG, 0xFFFE)))
                    {
                        Store (Local0, APQG)
                        Increment (Local1)
                    }
                    ElseIf (LAnd (LEqual (Local3, 0x0210), LEqual (APCH, 0xFFFE)))
                    {
                        Store (Local0, APCH)
                        Increment (Local1)
                    }
                    ElseIf (LAnd (LEqual (Local3, 0x0212), LEqual (APBI, 0xFFFE)))
                    {
                        Store (Local0, APBI)
                        Increment (Local1)
                    }
                    ElseIf (LAnd (LEqual (Local3, 0x0213), LEqual (APUS, 0xFFFE)))
                    {
                        Store (Local0, APUS)
                        Increment (Local1)
                    }
                }
                Increment (Local0)
            }

            // Detect QGAUGE full-scale current subtype (0x05): 0x04 = 10A, else 5A
            If (LLess (APQG, 512))
            {
                Store (LBRO (APQG, 0x05, 1), Local4)
                If (LEqual (Local4, 0x04))
                {
                    Store (305176, QGIS)
                }
                Else
                {
                    Store (152588, QGIS)
                }
            }

            Store (1, LBDI)
            Return (Zero)
        }

        // Convert raw QGAUGE 16-bit ADC voltage to millivolts: (194637 * raw) / 1000000
        Method (LBMV, 1, NotSerialized)
        {
            If (LOr (LEqual (Arg0, 0), LGreater (Arg0, 0xFFFF)))
            {
                Return (0)
            }
            Multiply (Arg0, 194637, Local0)
            Divide (Local0, 1000000, Local1, Local2)
            If (LOr (LLess (Local2, 2000), LGreater (Local2, 5000)))
            {
                Return (0)
            }
            Return (Local2)
        }

        // Piecewise-linear OCV (mV) -> SoC (0..1000 = 0.0..100.0%)
        Method (LBOV, 1, NotSerialized)
        {
            Store (DerefOf (Index (OCVV, 0)), Local0)
            If (LGreaterEqual (Arg0, Local0))
            {
                Return (1000)
            }
            Store (DerefOf (Index (OCVV, 17)), Local0)
            If (LLessEqual (Arg0, Local0))
            {
                Return (0)
            }

            Store (0, Local1)
            While (LLess (Local1, 17))
            {
                Store (DerefOf (Index (OCVV, Local1)), Local2)       // v_hi
                Store (DerefOf (Index (OCVV, Add (Local1, 1))), Local3) // v_lo
                If (LAnd (LLessEqual (Arg0, Local2), LGreater (Arg0, Local3)))
                {
                    Store (DerefOf (Index (OCVP, Local1)), Local4)       // p_hi
                    Store (DerefOf (Index (OCVP, Add (Local1, 1))), Local5) // p_lo
                    Subtract (Local2, Local3, Local6) // dv > 0
                    Subtract (Arg0, Local3, Local7)   // v - v_lo
                    Multiply (Local7, Subtract (Local4, Local5), Local0)
                    Divide (Local0, Local6, Local7, Local0)
                    Return (Add (Local5, Local0))
                }
                Increment (Local1)
            }

            Return (0)
        }

        // Query USBIN online state (1 = plugged in, 0 = unplugged)
        Method (LBUS, 0, Serialized)
        {
            Store (0, Local0)
            Acquire (LBMX, 0xFFFF)
            LBSC ()
            If (LLess (APUS, 512))
            {
                Store (LBRO (APUS, 0x10, 1), Local1)
                If (LAnd (LNotEqual (Local1, 0xFFFFFFFF), And (Local1, 0x10)))
                {
                    Store (1, Local0)
                }
            }
            Release (LBMX)
            Return (Local0)
        }

        Device (ADP1)
        {
            Name (_HID, "ACPI0003")
            Name (_UID, 0)
            Name (_DDN, "PMI632 USB Power Adapter (Redmi 9T)")
            Name (_PCL, Package () { \_SB })

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Method (_PSR, 0, Serialized)
            {
                Return (\_SB.LBUS ())
            }
        }

        Device (BAT0)
        {
            Name (_HID, "LIME0002")
            Name (_CID, "PNP0C0A")
            Name (_UID, 0)
            Name (_DDN, "Redmi 9T BN62 6000 mAh Battery (PMI632)")
            Name (_PCL, Package () { \_SB })

            Name (BSTP, Package (4)
            {
                0x00000001, // 0: State (bit 0 dischg, bit 1 chg, bit 2 critical)
                0xFFFFFFFF, // 1: Present Rate (mW)
                0xFFFFFFFF, // 2: Remaining Capacity (mWh)
                0xFFFFFFFF  // 3: Present Voltage (mV)
            })

            Method (_STA, 0, Serialized)
            {
                // 0x1F = present, enabled, shown, functional, battery present
                // 0x0F = bay present, no battery
                Store (0x1F, Local0)
                Acquire (\_SB.LBMX, 0xFFFF)
                \_SB.LBSC ()
                If (LLess (\_SB.APBI, 512))
                {
                    Store (\_SB.LBRO (\_SB.APBI, 0x10, 1), Local1)
                    // BATIF INT_RT_STS bit 5 = battery terminal missing
                    If (LAnd (LNotEqual (Local1, 0xFFFFFFFF), And (Local1, 0x20)))
                    {
                        Store (0x0F, Local0)
                    }
                }
                Release (\_SB.LBMX)
                Return (Local0)
            }

            // 13-element ACPI _BIF (mWh units, factory BN62 ATL 6000 mAh HV pack)
            Method (_BIF, 0, NotSerialized)
            {
                Return (Package (13)
                {
                    0x00000000,   // 0: Power Unit = mWh / mW
                    23220,        // 1: Design Capacity (6000 mAh * 3.87 V)
                    23189,        // 2: Last Full Charge Capacity (5992 mAh * 3.87 V)
                    0x00000001,   // 3: Battery Technology = Secondary (rechargeable)
                    3870,         // 4: Design Voltage (mV nominal)
                    2322,         // 5: Design Capacity of Warning (10%)
                    1161,         // 6: Design Capacity of Low (5%)
                    116,          // 7: Granularity 1 (low..warning)
                    232,          // 8: Granularity 2 (warning..full)
                    "BN62",       // 9: Model Number
                    "0001",       // 10: Serial Number
                    "LIon",       // 11: Battery Type
                    "Xiaomi/ATL"  // 12: OEM Information
                })
            }

            // Live 4-element ACPI _BST backed by PMI632 QGAUGE + SMB5
            Method (_BST, 0, Serialized)
            {
                Name (VRAW, 0xFFFFFFFF)
                Name (IRAW, 0xFFFFFFFF)
                Name (CSTS, 0xFFFFFFFF)
                Name (USTS, 0xFFFFFFFF)

                Acquire (\_SB.LBMX, 0xFFFF)
                \_SB.LBSC ()

                If (LLess (\_SB.APQG, 512))
                {
                    // Atomic 16-bit reads prevent low/high byte tearing
                    Store (\_SB.LBRO (\_SB.APQG, 0xC0, 2), VRAW) // LAST_ADC_V
                    If (LOr (LEqual (VRAW, 0), LEqual (VRAW, 0xFFFFFFFF)))
                    {
                        Store (\_SB.LBRO (\_SB.APQG, 0x80, 2), VRAW) // S2_NORMAL_AVG_V
                    }
                    If (LOr (LEqual (VRAW, 0), LEqual (VRAW, 0xFFFFFFFF)))
                    {
                        Store (\_SB.LBRO (\_SB.APQG, 0x74, 2), VRAW) // S3_GOOD_OCV_V
                    }
                    If (LOr (LEqual (VRAW, 0), LEqual (VRAW, 0xFFFFFFFF)))
                    {
                        Store (\_SB.LBRO (\_SB.APQG, 0x70, 2), VRAW) // S7_PON_OCV_V
                    }
                    Store (\_SB.LBRO (\_SB.APQG, 0xC2, 2), IRAW) // LAST_ADC_I (s16 LE)
                }

                If (LLess (\_SB.APCH, 512))
                {
                    Store (\_SB.LBRO (\_SB.APCH, 0x06, 1), CSTS) // BATTERY_CHARGER_STATUS_1
                }
                If (LLess (\_SB.APUS, 512))
                {
                    Store (\_SB.LBRO (\_SB.APUS, 0x10, 1), USTS) // USBIN INT_RT_STS
                }
                Release (\_SB.LBMX)

                // Convert voltage to mV (Local0)
                Store (0, Local0)
                If (LNotEqual (VRAW, 0xFFFFFFFF))
                {
                    Store (\_SB.LBMV (VRAW), Local0)
                }

                // Decode signed 16-bit current: Local1 = mag_mA, Local2 = is_chg_current, Local3 = rate_mW
                Store (0, Local1)
                Store (0, Local2)
                Store (0xFFFFFFFF, Local3)
                If (LNotEqual (IRAW, 0xFFFFFFFF))
                {
                    If (LGreater (IRAW, 0x7FFF))
                    {
                        Subtract (0x10000, IRAW, Local4)
                        Store (1, Local2)
                    }
                    Else
                    {
                        Store (IRAW, Local4)
                        Store (0, Local2)
                    }
                    // i_uA = (mag * QGIS) / 1000
                    Multiply (Local4, \_SB.QGIS, Local5)
                    Divide (Local5, 1000, Local6, Local5)
                    Divide (Local5, 1000, Local6, Local1) // mag_mA
                    If (LGreater (Local0, 0))
                    {
                        // rate_mW = (i_uA * v_mV) / 1000000
                        Multiply (Local5, Local0, Local6)
                        Divide (Local6, 1000000, Local7, Local3)
                    }
                }

                // Determine charging / discharging / full state (Local4)
                // SMB5 CHGR_STATUS1[2:0]: 1=trickle, 2=pre, 3=fullon, 4=taper, 5=terminate
                Store (0x00000001, Local4) // Default: discharging
                Store (0, Local5)          // USB online
                If (LAnd (LNotEqual (USTS, 0xFFFFFFFF), And (USTS, 0x10)))
                {
                    Store (1, Local5)
                }
                If (LNotEqual (CSTS, 0xFFFFFFFF))
                {
                    And (CSTS, 0x07, Local6)
                    If (LAnd (LGreaterEqual (Local6, 1), LLessEqual (Local6, 4)))
                    {
                        Store (0x00000002, Local4) // Charging
                    }
                    ElseIf (LAnd (LEqual (Local6, 5), LEqual (Local5, 1)))
                    {
                        Store (0x00000000, Local4) // Terminated / full on AC
                    }
                    ElseIf (LEqual (Local5, 1))
                    {
                        // USB plugged in, charger inhibit/pause/disabled: rely on current sign
                        If (LAnd (LEqual (Local2, 1), LGreater (Local1, 20)))
                        {
                            Store (0x00000002, Local4)
                        }
                        Else
                        {
                            Store (0x00000000, Local4)
                        }
                    }
                }
                ElseIf (LAnd (LEqual (Local5, 1), LEqual (Local2, 1)))
                {
                    Store (0x00000002, Local4)
                }

                // Compute IR-compensated OCV and remaining capacity (mWh) in Local5
                Store (0xFFFFFFFF, Local5)
                If (LGreater (Local0, 0))
                {
                    // R_int ~ 60 mOhm, clamped to 400 mV
                    Divide (Multiply (Local1, 60), 1000, Local7, Local6)
                    If (LGreater (Local6, 400))
                    {
                        Store (400, Local6)
                    }
                    If (LEqual (Local2, 1))
                    {
                        If (LGreater (Local0, Local6))
                        {
                            Subtract (Local0, Local6, Local7)
                        }
                        Else
                        {
                            Store (Local0, Local7)
                        }
                    }
                    Else
                    {
                        Add (Local0, Local6, Local7)
                    }

                    // If charger reports terminated while plugged in, report 100.0%
                    If (LAnd (LNotEqual (CSTS, 0xFFFFFFFF), LAnd (LEqual (And (CSTS, 0x07), 5), LEqual (Local4, 0))))
                    {
                        Store (1000, Local6)
                    }
                    Else
                    {
                        Store (\_SB.LBOV (Local7), Local6)
                    }

                    // Simple smoothing against brief load transients once seeded
                    If (LEqual (\_SB.LBSV, 1))
                    {
                        Divide (Add (Multiply (\_SB.LBSO, 3), Local6), 4, Local7, Local6)
                    }
                    Store (Local6, \_SB.LBSO)
                    Store (1, \_SB.LBSV)

                    // rem_mWh = (23189 * soc_tenths) / 1000
                    Divide (Multiply (23189, Local6), 1000, Local7, Local5)

                    // Set critical flag (bit 2) below 5.0% when not charging
                    If (LAnd (LLess (Local6, 50), LEqual (And (Local4, 0x02), 0)))
                    {
                        Or (Local4, 0x04, Local4)
                    }
                }

                Store (Local4, Index (BSTP, 0))
                Store (Local3, Index (BSTP, 1))
                Store (Local5, Index (BSTP, 2))
                If (LGreater (Local0, 0))
                {
                    Store (Local0, Index (BSTP, 3))
                }
                Else
                {
                    Store (0xFFFFFFFF, Index (BSTP, 3))
                }

                Return (BSTP)
            }
        }
    }
}
