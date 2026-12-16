# Mesa overlay for Adreno 610 (lime, SM6115)

Clean-room UMD shim targeting `max8rr8/mesa@viogpu_win` (freedreno/d3d10umd).

## Files

- `limegpu_escape.h` — MSM escape parameter IDs (chip ID, GMEM, max MHz).
- `fd_lime_wddm.c` — WDDM UMD init stub (queries chip identity via escape).
- `meson_cross_arm64.ini` — Meson cross file for `clang-cl --target=aarch64-pc-windows-msvc`.
- `build_mesa.ps1` — clones Mesa, configures with `-Db_vscrt=mt`, builds with Ninja.
- `compat/` — placeholder for Windows SDK compatibility headers.

## Build

```powershell
.\build_mesa.ps1
```

Output: `mesa/build-arm64/.../limegpu_d3d10.dll` — copy to `drivers/dist/`
alongside `LimeGpu.sys` and install with `pnputil /add-driver`.

## Notes

This overlay does **not** fabricate unverified `git apply` patch hunks.
Upstream Mesa changes for SM6115/A610 should be contributed via the
`viogpu_win` branch directly; this directory only carries the lime-specific
escape header and cross-build configuration.
