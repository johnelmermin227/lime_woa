# Adreno 610 GPU driver (lime, SM6115)

WDDM 1.3 Display+Render KMD (`LimeGpu/`) + Mesa freedreno/d3d10umd UMD
(`mesa-overlay/`) for the Qualcomm Adreno 610 in the Xiaomi Redmi 9T.

## ACPI

`drivers/acpi/ssdt-gpu.asl` exposes `\_SB.GPU0` (`ACPI\LIME0003`) with
non-overlapping MMIO (kgsl, cx_dbgc, gmu, gpucc, cx_mem, smmu) and GSIV 209.
No `_CID` is set so Windows Update will not bind an incompatible OEM
`qcdxkm` package. Set the NVRAM variable `LimeDisableGpu` (or patch
`\_SB.GPUE` to 0) to stay on the UEFI GOP / Microsoft Basic Display Driver.

## KMD (`LimeGpu/`)

- `lime_hw.c` — SM6115 `CLK_ALPHA_PLL_TYPE_DEFAULT` PLLs, `gx_gfx3d_rcg`
  (PLL0_AUX2=2, PLL1_AUX=3, GPLL0=5), SMMUv2 CB0, `hbb=14` → UBWC `0x0B`,
  `a630_sqe.fw` CP_ME_INIT, zap PAS 13 split `.mdt`/`.bNN` + `.mbn`.
- `lime_msm.c` — `D3DKMTEscape` MSM ioctl shim for freedreno.
- `lime_disp.c` — 1080x2340@60Hz GOP FB (0x5C000000) + CPU blit + synthetic VSync.
- `lime_ddi.c` — WDDM 1.3 DDI (CreateDevice, VidPN, post-display).

Safe default: GPLL0/2 = 300 MHz; cap ≤950 MHz. Registry flags:
`gpu.disable`, `gpu.600`, `gpu.mhz`, `gpu.hbb`, `gpu.gmem`.

## UMD (`mesa-overlay/`)

Build with `build_mesa.ps1` (clang-cl, Meson/Ninja, `-Db_vscrt=mt`).
See `mesa-overlay/README.md` for details.

## Firmware

- `a630_sqe.fw` (CP microcode)
- `a610_zap` (PAS 13, split `.mdt`/`.bNN` + `.mbn` at 0x55A15000/0x2000)

## References

- `MakrSas/topaz-woa` (SM6225 WoA patterns; clean-room only — no verbatim copies)
- Linux `sm6115.dtsi`, `gpucc-sm6115.c`, `a6xx_gpu.c` (UBWC config)
