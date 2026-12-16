# Lime WOA

Custom UEFI firmware for the **Xiaomi Redmi 9T (`lime`)**, built on
[Project Mu](https://microsoft.github.io/mu/) via
[Project-Silicium/Mu-Silicium](https://github.com/Project-Silicium/Mu-Silicium),
aimed at booting **Windows on ARM** (and eventually Linux) on this device.

| | |
|---|---|
| **Device** | Xiaomi Redmi 9T (`lime`) |
| **SoC** | Qualcomm SM6115 (Snapdragon 662) — Kamorta platform |
| **Architecture** | AARCH64 |
| **Upstream base** | Mu-Silicium [`f00902f`](https://github.com/Project-Silicium/Mu-Silicium/commit/f00902f74c0e72fd9ecff3392368e757b3bd5b6e) (2026-12-06) |
| **Status** | Scaffold of upstream lime support — see [STATUS.md](STATUS.md) |

> [!CAUTION]
> Always test with `fastboot boot` only. **Never** `fastboot flash boot` or
> write any Android partition — a bad image can hard-brick the device.

## What this repository is

This is a **lime-focused snapshot** of the Mu-Silicium source tree at the pinned
commit above: the full toolchain and platform packages needed to build
`lime` UEFI, with other devices' packages and assets removed (~31 MB of source
instead of ~300 MB).

| Path | Contents |
|---|---|
| `Platforms/Xiaomi/limePkg/` | Device package: `lime.dsc`, `lime.fdf`, `lime.dec`, `DeviceBuild.py`, `Include/`, `Library/MemoryMapLib`, `Library/ConfigurationMapLib` |
| `Silicon/Qualcomm/KamortaPkg/` | SM6115 SoC platform package (shared DSC/FDF includes, SEC, `UsbPwrEnablerDxe`) |
| `Silicon/Silicium/SiliciumPkg/` | Silicium core: SEC, SimpleFbDxe, RamManagerDxe, SMBIOS, boot manager, etc. |
| `BootShim/` | Assembly shim prepended to the FD (`BootShim.S` + Makefile) |
| `Resources/Configs/lime.toml` | FD base/size and Android boot image parameters |
| `Resources/DTBs/lime.dtb` | Device tree appended to the boot image |
| `Resources/Scripts/mkbootimg.py` | AOSP boot-image packer |
| `Resources/MuPatches/` | Patches applied to the Mu submodules during build |
| `build_uefi.py`, `setup_env.sh`, `pip-requirements.txt` | Build driver and environment setup |
| `drivers/` | **Experimental Windows-on-ARM drivers** (touch/wifi/audio) + ACPI samples — see [`drivers/README.md`](drivers/README.md) |
| `docs/WINDOWS-DRIVERS.md` | Driver build/sign/test workflow |

Submodules (pinned to the same SHAs as upstream Mu-Silicium):

| Submodule | Upstream | Pinned commit |
|---|---|---|
| `Mu_Basecore` | [microsoft/mu_basecore](https://github.com/microsoft/mu_basecore) (`release/202608`) | `b4c49a7` |
| `Common/Mu` | [microsoft/mu_plus](https://github.com/microsoft/mu_plus) (`release/202608`) | `1dc35b3` |
| `Common/Mu_OEM_Sample` | [microsoft/mu_oem_sample](https://github.com/microsoft/mu_oem_sample) (`release/202608`) | `6d85c36` |
| `Silicium-ACPI` | [Project-Silicium/Silicium-ACPI](https://github.com/Project-Silicium/Silicium-ACPI) | `84da366` |
| `Binaries` | [Project-Silicium/Device-Binaries](https://github.com/Project-Silicium/Device-Binaries) | `f878f99` |
| `Silicon/Silicium/OpensslPkg/.../openssl` | [openssl/openssl](https://github.com/openssl/openssl) | `67b5686` |

> [!NOTE]
> `Binaries/` contains prebuilt Qualcomm DXE drivers for `lime`
> (`Binaries/lime/QcomPkg/...`) extracted from stock XBL. They are **not**
> open-source and are not redistributed by this repository beyond the official
> Device-Binaries submodule. The firmware cannot build without them.

## Building (Linux recommended)

```bash
git clone --recursive https://github.com/johnelmermin227/lime_woa.git
cd lime_woa
./setup_env.sh -p apt          # apt | dnf | pacman
python3 build_uefi.py -d lime  # add -r DEBUG for a debug build
```

Output: **`Mu-lime.img`** (Android boot image: BootShim + `SILICIUM_UEFI.fd`,
gzip-compressed, DTB appended, header v1).

## Testing on-device

The Redmi 9T bootloader may not implement `fastboot boot` (it can respond
`Unknown command` even when the bootloader is unlocked). Do not assume that
unlocking enables temporary boot, and do not blindly `fastboot flash` this
image: it replaces a boot partition and can prevent Android from booting.

Before testing, identify the device's boot-slot/partition layout and follow a
lime-specific Windows-on-ARM flashing/recovery procedure. Back up the original
boot image and confirm you can restore it before writing any partition. The
image produced here is `Mu-lime.img`; it is not a recovery image.

### Windows

Install Git, Python ≥ 3.11, LLVM, VS Build Tools and GnuMake32 (see
[Building.md](Building.md) upstream notes), then:

```cmd
python -m pip install -r pip-requirements.txt
python build_uefi.py -d lime
```

Set `CLANGPDB_AARCH64_PREFIX=aarch64-linux-gnu-` on Linux (the setup script
does this for the current shell; export it in yours before building).

## Firmware layout

| Item | Value |
|---|---|
| FD base / size | `0x5FC00000` / `0x300000` (3 MB) |
| FD name | `SILICIUM_UEFI.fd` → `Build/limePkg/<TARGET>_CLANGPDB/FV/` |
| Toolchain | `CLANGPDB` (clang + lld, aarch64-linux-gnu binutils) |
| Build driver | edk2-pytool-extensions (stuart) via `limePkg/DeviceBuild.py` |
| Kernel compression | gzip, DTB appended |
| Memory base | `0x40000000` (DDR), CPU stack `0x5FF90000` |
| Framebuffer | 1080×2340, 32 bpp (SimpleFbDxe) |

## Updating from upstream

This repository is a trimmed snapshot, so a plain `git pull` from Mu-Silicium
will not merge cleanly. To re-sync:

```bash
git remote add upstream https://github.com/Project-Silicium/Mu-Silicium.git
git fetch upstream main
# re-import the paths you care about, e.g.:
git checkout upstream/main -- Platforms/Xiaomi/limePkg Silicon BootShim Resources build_uefi.py
git submodule update --init
```

Then re-apply the lime-focused trims and verify the pinned submodule SHAs.

## Credits

- [Project-Silicium](https://github.com/Project-Silicium) —
  [Mu-Silicium](https://github.com/Project-Silicium/Mu-Silicium), the upstream
  this repository is built from; `lime` port by
  [Robotix](https://github.com/Robotix22/).
- [Microsoft](https://github.com/microsoft/) for
  [Project Mu](https://microsoft.github.io/mu/) (`Mu_Basecore`, `mu_plus`).
- [WOA-Project](https://github.com/WOA-Project/) for
  [mu_andromeda_platforms](https://github.com/WOA-Project/mu_andromeda_platforms/),
  the base of Mu-Silicium.
- [Project Aloha](https://github.com/Project-Aloha/) for
  [mu_aloha_platforms](https://github.com/Project-Aloha/mu_aloha_platforms/),
  used as SoC reference.

## License

BSD-2-Clause for the platform code (see [LICENSE](LICENSE)); GPL components live
in `GPLDrivers`, `GPLApplications` and `GPLLibrary` directories where present.
The `Binaries/` submodule keeps Qualcomm's original licensing.
