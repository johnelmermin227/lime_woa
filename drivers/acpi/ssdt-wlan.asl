/*
 * ssdt-wlan.asl — expose the WCN3990 WLAN/BT device to Windows.
 *
 * On bengal-class platforms the WCN3990 sits behind PCIe (verify for SM6115
 * against the stock ACPI dump! some generations use SDIO instead). Windows
 * PCI enumeration binds the Qualcomm WLAN driver by PCI VEN/DEV ID — in that
 * case NO SSDT is needed at all and this file documents only what to check.
 */
DefinitionBlock ("", "SSDT", 2, "LIME", "WLAN", 0x00000001)
{
    /* Case A — PCIe: check Device Manager for an unknown network controller
     * with VEN_17CB (Qualcomm) after boot. If the PCIe root port is already
     * in the DSDT, nothing to add here; the INF just needs the ID.
     * TODO: record the observed PCI ID (e.g. 17CB:001E-ish) in
     * drivers/wifi/NOTES.md and match it in the adapted INF.
     */

    /* Case B — platform/SDIO device node (only if the dump shows one):
     *   External (\_SB.XXX, DeviceObj)
     *   Scope (\_SB.XXX) {
     *       Device (WLAN) {
     *           Name (_HID, "QCOM2010")   // TODO: real HID from stock dump
     *           Name (_UID, 0)
     *           // _CRS: SDIO slot / power / enable GPIOs per stock DSDT
     *       }
     *   }
     */
}
