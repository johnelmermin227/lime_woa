# GPU — Adreno 610 on Windows (Mesa freedreno + d3d10umd + WDDM KMD)

Port plan for `lime`, following the **proven** Adreno 610 stack from
[MakrSas/topaz-woa](https://github.com/MakrSas/topaz-woa) (Redmi Note 12 4G,
SM6225 — **same GPU, same register blocks as lime's SM6115**; their hardware
reference is literally `sm6115.dtsi`).

> The topaz README states the working stack: "`TopazGpuW` (WDDM KMD) +
> Mesa freedreno/d3d10umd UMD, needs the GPU0 UEFI image". Everything below
> translates that to lime.

## Architecture (as proven on topaz, adapted)

```
 DWM / apps (D3D11 on feature level 10)
   │  D3D10 DDI
 limegpu_d3d10.dll  = Mesa d3d10umd (gallium frontend)
   │                  tgsi_to_nir → ir3 (Adreno shader ISA)
   │                  → freedreno a6xx gallium (A610 is upstream)
   │                  → freedreno "msm" backend over a WDDM winsys (fd_wddm.c):
   │                     DRM ioctls (GEM_NEW/SUBMIT/WAIT_FENCE…) = D3DKMTEscape
   │  pfnEscapeCb / pfnPresentCb
 LimeGpuW.sys (WDDM 2.x KMD: display + render)
   ├─ power: GPU CC GDSCs/clocks, gpu_cc_pll0, zap shader via TZ (PAS 13)
   ├─ identity SMMU context, CP ring, SQE microcode, CP_ME_INIT
   ├─ msm escapes: GEM BOs (contiguous, identity-mapped), submit, fences
   └─ display: VidPN/mode set, flips = MDP scanout of the DWM primary
   ▲ "GPU0 UEFI image": the KMD takes over the UEFI framebuffer handed
     off by the firmware (POST fb). Keep the UEFI GOP framebuffer and its
     base/size visible to the KMD, exactly like topaz.
```

A second reference for the same idea on a different GPU: the
[WOA-AT-ELISH](https://github.com/sjkxciuciu/WOA-AT-ELISH) port (Adreno 650)
runs DWM on `d3d10umd + zink → turnip (freedreno Vulkan) with a WDDM winsys →
own WDDM KMD` — see their `gpu-kmd/`, `gpu-mesa/` if the Gallium path needs a
Vulkan intermediate.

## Why not Qualcomm's Windows driver (from topaz's research — read P8_gpu.md)

The SD7c `qcdx7180` package (Qualcomm-Reference-Drivers `7180_CLS`) targets
Adreno 618-class chips **with a GMU**. The A610 has **no GMU** (Linux drives
it through a "GMU wrapper"), and the UMD↔KMD protocol is private. Path
rejected; open-source stack chosen.

## Stages (topaz's proven G1→G4, plan your equivalents)

| Stage | What | topaz status |
|---|---|---|
| G1 | KMDF bring-up driver ("GPU alive"): clocks/GDSCs, identity GPU SMMU, zap via TZ PAS 13, SQE, ring, CP_ME_INIT, CP_MEM_WRITE test | ✅ done there |
| G2 | WDDM **render-only** KMD + display adapter (VidPN, POST fb, flips, vsync) | ✅ done there |
| G3 | Mesa UMD: `d3d10umd` + freedreno a6xx + WDDM winsys, ARM64 Windows CI | ✅ done there |
| G4 | DWM on GPU + tuning (UBWC, GMEM, clocks, CX/RPM votes) | ✅ done there |

### Gotchas they paid for (do not re-learn these)

* **Never read GPU (0x5900000) or GPU SMMU registers with GDSCs/clocks off — the bus hangs.**
* CX GDSC on **before** the GPU CC cxo/ahb branches report running.
* Zap: PAS mem_setup size must be **4 KB-aligned**; `PAS shutdown(13)` before re-init.
* SQE (`a630_sqe.fw`): drop the first dword. Keep GPU buffers contiguous, **below 4 GB**
  (A610 `ADRENO_QUIRK_4GB_VA`), `MmNonCached`.
* Never `devcon restart/update` the KMD while DWM holds it (PnP lock) — use
  guard-file install + normal reboot.

## lime hardware facts (verified from `Resources/DTBs/lime.dts`)

| Block | Value | topaz value | Match |
|---|---|---|---|
| GPU regs (kgsl-3d0) | `0x5900000`, size `0x90000` (+ cx_dbgc `0x5961000`, `0x800`) | same | ✅ |
| GPU IRQ | SPI `0xB1` (177), level high | same | ✅ |
| Chip id | `0x06010000` (Adreno 610) | `0x06010001` (v2) | minor rev |
| GPU CC | `qcom,gpucc@5990000` ("bengal-gpucc") | khaje-gpucc, ref `gpucc-sm6115.c` | same family |
| GPU_CX_GDSC | `0x599106c` | same | ✅ |
| GPU_GX_GDSC | `0x599100c` | same | ✅ |
| Zap firmware | `a610_zap` (vendor partition) | same | ✅ |
| SQE | `a630_sqe.fw` (use the **vendor** copy first) | same | ✅ |
| Zap mem region | TODO — topaz used `0x55B15000` (inside PIL reserved) | | check lime MemoryMapLib |
| SMMU | TODO — topaz GPU SMMU `0x59a0000` | | confirm in lime.dts/Linux |

So: **port `TopazGpu`/`TopazGpuW` nearly as-is** (rename to `LimeGpu`/`LimeGpuW`),
re-verify the clock/GDSC sequence against `gpucc-sm6115.c`/bengal, and diff the
hw_init register list for chip rev v1 vs v2.

## UEFI side ("GPU0 UEFI image")

1. **Framebuffer handoff** — the KMD's display path consumes the UEFI
   framebuffer (topaz: 0x5C000000, 1080x2400 XRGB8888 continuous splash).
   Keep `SimpleFbDxe` in `lime.fdf` (already there) and make the FB base/size
   discoverable to the Windows KMD the same way topaz's `TopazGpuW` finds it
   (check their INF/KMD for the contract — memory region in the UEFI map, a
   PCD, or ACPI — verify when porting).
2. **Memory map** — reserve the zap-shader region (topaz: `0x55B15000`, 0x2000,
   inside the PIL reserved region so Windows never uses it). Verify lime's
   `MemoryMapLib` (already reserves QSEE) covers the same PIL blob.
3. **GPU0 device/binding** — topaz's drivers are **root-enumerated**
   (`devcon install <Name>.inf Root\<Name>`) and their display driver "yields
   to GPU0" when the GPU adapter arrives. Mirror their INF naming so the
   display + render adapters compose like theirs.

## Mesa notes (important)

* `d3d10umd` was **removed from Mesa in 26.3 (Oct 2026)** — it was the last
  TGSI user. Either build from **Mesa ≤ 26.2.x** or vendor the frontend (what
  topaz does in [`mesa-overlay/`](https://github.com/MakrSas/topaz-woa/tree/main/mesa-overlay)).
* topaz's `mesa-overlay` also carries the **WDDM winsys** (`fd_wddm.c`) and
  a6xx fixes (e.g. full-quads helper lanes for FS). Start from their overlay,
  rebrand the DLL, adjust chip id/hacks for A610 rev 1.
* Build: Mesa for Windows ARM64 (Meson + clang-cl/llvm-mingw; see their
  `.github/workflows/mesa.yml`).

## Work order for lime

1. Read topaz `docs/P8_gpu.md` + `docs/HANDOFF_p8_gpu.md` end to end.
2. G1 `LimeGpu` KMDF bring-up driver (port their `drivers/TopazGpu`).
3. G2 `LimeGpuW` WDDM KMD (port `drivers/TopazGpuW` + `TopazDisplay` lessons).
4. G3 Mesa UMD (their `mesa-overlay`, renamed).
5. G4 tuning + document differences in `STATUS.md`.

Firmware to extract from the phone (Linux root): `/vendor/firmware_mnt/image/a610_zap.mdt + .b00-.b02`
and the vendor `a630_sqe.fw`. **Do not commit firmware blobs** — document how
to extract them (like `Binaries/`).
