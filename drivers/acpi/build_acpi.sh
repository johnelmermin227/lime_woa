#!/usr/bin/env bash
# Compile custom Xiaomi Redmi 9T (lime) ACPI SSDTs into Platforms/Xiaomi/limePkg/AcpiTables/*.aml
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SRC_DIR="${ROOT_DIR}/drivers/acpi"
OUT_DIR="${ROOT_DIR}/Platforms/Xiaomi/limePkg/AcpiTables"

if ! command -v iasl >/dev/null 2>&1; then
    echo "Error: iasl (ACPICA compiler) not found in PATH." >&2
    echo "Install it via: sudo apt install acpica-tools  (or dnf/pacman equivalent)" >&2
    exit 1
fi

mkdir -p "${OUT_DIR}"

# Controller namespace must be compiled first for client-table load order.
TABLES=(ssdt-buses ssdt-battery ssdt-touch ssdt-gpu ssdt-wlan ssdt-audio)
for t in "${TABLES[@]}"; do
    echo "Compiling ${t}.asl -> Platforms/Xiaomi/limePkg/AcpiTables/${t}.aml"
    iasl -ve -p "${OUT_DIR}/${t}" "${SRC_DIR}/${t}.asl"
done

echo "Done. Compiled ${#TABLES[@]} SSDT tables."
