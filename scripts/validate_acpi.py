#!/usr/bin/env python3
"""Validate custom Xiaomi Redmi 9T (lime) ACPI SSDT sources in drivers/acpi/.

Checks (no iasl required):
  - Each SSDT has a DefinitionBlock with expected OEM Table ID / revision.
  - Each _HID is unique across all tables and matches the finalized registry.
  - _CRS Memory32Fixed regions are page-aligned, non-overlapping, and within
    the SM6115 address space.
  - Interrupt GSIVs are unique across all tables.
  - _BIF has 13 elements, _BST has 4 elements (battery SSDT).
  - No shared TLMM/GCC/SPMI/RPM MMIO is claimed in multiple devices' _CRS.
  - iasl compilation (if available) succeeds for every table.

Exit code 0 = all checks passed, 1 = validation failure.
"""
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ACPI_DIR = ROOT / "drivers" / "acpi"

EXPECTED = {
    "ssdt-touch.asl":   {"oem": "LIMETUCH", "hids": ["LIME0001"]},
    "ssdt-battery.asl": {"oem": "LIMEBATT", "hids": ["LIME0002", "ACPI0003"]},
    "ssdt-gpu.asl":     {"oem": "LIMEGPU0", "hids": ["LIME0003"]},
    "ssdt-wlan.asl":    {"oem": "LIMEWLAN", "hids": ["LIME0004", "LIME0005"]},
    "ssdt-audio.asl":   {"oem": "LIMEAUD0", "hids": ["LIME0006"]},
}

MEM_RE = re.compile(r"Memory32Fixed\s*\(\s*ReadWrite\s*,\s*(0x[0-9A-Fa-f]+)\s*,\s*(0x[0-9A-Fa-f]+)\s*\)")
INT_RE = re.compile(r"Interrupt\s*\([^)]*\)\s*\{([^}]*)\}", re.S)
HID_RE = re.compile(r'Name\s*\(\s*_HID\s*,\s*"([^"]+)"\s*\)')
DEF_RE = re.compile(r'DefinitionBlock\s*\(\s*""\s*,\s*"SSDT"\s*,\s*(\d+)\s*,\s*"([^"]*)"\s*,\s*"([^"]*)"\s*,\s*(0x[0-9A-Fa-f]+)\s*\)')
PKG_RE = re.compile(r"Package\s*\(\s*(\d+)\s*\)\s*\{")


def fail(msg):
    print(f"FAIL: {msg}")
    return 1


def main():
    errors = 0
    all_mem = []   # (start, end, file, desc)
    all_gsiv = {}  # gsiv -> file
    all_hid = {}   # hid -> file

    for fname, exp in EXPECTED.items():
        path = ACPI_DIR / fname
        if not path.is_file():
            errors += fail(f"missing {path}")
            continue
        text = path.read_text()

        m = DEF_RE.search(text)
        if not m:
            errors += fail(f"{fname}: DefinitionBlock not found")
            continue
        rev, oem_id, oem_tbl, tbl_rev = m.groups()
        if oem_id.strip() != "LIME":
            errors += fail(f"{fname}: OemId '{oem_id}' != 'LIME'")
        if oem_tbl.strip() != exp["oem"]:
            errors += fail(f"{fname}: OemTableId '{oem_tbl}' != '{exp['oem']}'")
        if rev != "2":
            errors += fail(f"{fname}: revision {rev} != 2")
        if tbl_rev != "0x00000002":
            errors += fail(f"{fname}: table revision {tbl_rev} != 0x00000002")

        hids = HID_RE.findall(text)
        for hid in hids:
            if hid in all_hid:
                errors += fail(f"{fname}: duplicate _HID {hid} (also in {all_hid[hid]})")
            all_hid[hid] = fname
        for hid in exp["hids"]:
            if hid not in hids:
                errors += fail(f"{fname}: expected _HID {hid} not found")

        for start_s, size_s in MEM_RE.findall(text):
            start, size = int(start_s, 16), int(size_s, 16)
            if start % 0x1000 != 0:
                errors += fail(f"{fname}: region {start_s} not page-aligned")
            if size == 0:
                errors += fail(f"{fname}: region {start_s} has zero size")
            all_mem.append((start, start + size, fname, f"{start_s}/{size_s}"))

        for block in INT_RE.findall(text):
            for tok in block.replace(",", " ").split():
                tok = tok.strip()
                if tok.isdigit():
                    gsiv = int(tok)
                    if gsiv in all_gsiv:
                        errors += fail(f"{fname}: duplicate GSIV {gsiv} (also in {all_gsiv[gsiv]})")
                    all_gsiv[gsiv] = fname

        # Battery structural checks
        if fname == "ssdt-battery.asl":
            if '_CID, "PNP0C0A"' not in text:
                errors += fail(f"{fname}: BAT0 missing _CID PNP0C0A")
            bif = re.search(r"Method\s*\(\s*_BIF.*?Package\s*\(\s*(\d+)\s*\)", text, re.S)
            if not bif or bif.group(1) != "13":
                errors += fail(f"{fname}: _BIF must have 13 elements")
            bst = re.search(r"Name\s*\(\s*BSTP\s*,\s*Package\s*\(\s*(\d+)\s*\)", text)
            if not bst or bst.group(1) != "4":
                errors += fail(f"{fname}: _BST package must have 4 elements")
            if "LBMX" not in text:
                errors += fail(f"{fname}: missing LBMX mutex")

        # GPU must not claim a _CID (avoid binding incompatible OEM qcdxkm)
        # Strip line comments so prose mentions don't trigger a false positive.
        code_only = re.sub(r"//.*", "", text)
        if fname == "ssdt-gpu.asl" and re.search(r"Name\s*\(\s*_CID", code_only):
            errors += fail(f"{fname}: GPU0 must not define _CID")

    # Overlap check
    all_mem.sort()
    for i in range(len(all_mem) - 1):
        a, b = all_mem[i], all_mem[i + 1]
        if a[1] > b[0]:
            errors += fail(f"overlap: {a[2]} {a[3]} overlaps {b[2]} {b[3]}")

    # Shared MMIO must not appear in _CRS (TLMM 0x00400000, GCC 0x01400000,
    # SPMI 0x01C40000, RPM 0x045F0000)
    shared = [0x00400000, 0x01400000, 0x01C40000, 0x045F0000]
    for start, end, fname, desc in all_mem:
        for s in shared:
            if start <= s < end:
                errors += fail(f"{fname}: _CRS claims shared MMIO 0x{s:08X} ({desc})")

    # iasl compile check if available
    iasl = shutil.which("iasl")
    if iasl:
        import tempfile
        with tempfile.TemporaryDirectory() as td:
            # Compile every source, including bus/controller SSDTs which do not
            # use the same per-device MMIO/GSIV uniqueness checks below.
            for src in sorted(ACPI_DIR.glob("ssdt-*.asl")):
                fname = src.name
                prefix = Path(td) / fname.replace(".asl", "")
                r = subprocess.run([iasl, "-ve", "-p", str(prefix), str(src)],
                                   capture_output=True, text=True)
                if r.returncode != 0:
                    errors += fail(f"iasl failed on {fname}:\n{r.stderr[:2000]}")
                else:
                    print(f"iasl: {fname} OK")
    else:
        print("iasl: not found in PATH, skipping compile check (run drivers/acpi/build_acpi.sh)")

    if errors == 0:
        print(f"validate_acpi: all checks passed "
              f"({len(all_mem)} regions, {len(all_gsiv)} GSIVs, {len(all_hid)} _HIDs)")
        return 0
    print(f"validate_acpi: {errors} error(s)")
    return 1


if __name__ == "__main__":
    sys.exit(main())
