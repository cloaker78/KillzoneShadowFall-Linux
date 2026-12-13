# Building on Linux

This branch ports the native **Killzone Shadow Fall** PC port (loader, HLE runtime, Killzone gameplay/camera/prompt hooks, shadPS4 Vulkan backend, and launcher) to Linux x86-64.

## Requirements

- An x86-64 CPU and a Vulkan 1.3-capable GPU/driver.
- Your decrypted **CUSA00190 / 01.81** dump, including `eboot.bin`, `all_programs.prx`, `sce_module`, `sce_sys`, and the data directories.
- Build dependencies: GCC or Clang, CMake (>= 3.24), Ninja, pkg-config, Vulkan headers/loader, SDL3, FFmpeg (`libavcodec`, `libavformat`, `libavutil`, `libswscale`, `libswresample`), Boost, fmt, tsl-robin-map, xxhash, glslang, Zydis, X11, Wayland. (`VulkanMemoryAllocator` falls back to the vendored header in `gpu/third_party/vma/` if not installed on the system.)
- Python 3 with Tkinter and Pillow (`python3-pillow` or `pip install pillow`).

### Arch / CachyOS

```bash
sudo pacman -S --needed base-devel cmake ninja pkgconf vulkan-headers vulkan-icd-loader \
  sdl3 ffmpeg boost fmt robin-map xxhash glslang zydis libx11 wayland tk python-pillow
```

### Ubuntu / Debian

```bash
sudo apt install build-essential cmake ninja-build pkg-config libvulkan-dev vulkan-tools \
  libsdl3-dev libavcodec-dev libavformat-dev libavutil-dev libswscale-dev libswresample-dev \
  libboost-dev libfmt-dev robin-map-dev libxxhash-dev glslang-tools libzydis-dev \
  libx11-dev libwayland-dev python3-tk python3-pil
```

### NixOS

A `shell.nix` is included at the repository root:

```bash
nix-shell shell.nix --run 'KZSF_LTO=OFF bash build.sh'
```

## Build

```bash
git clone --recursive --branch linux-port https://github.com/cloaker78/KillzoneShadowFall-Linux.git
cd KillzoneShadowFall-Linux
KZSF_LTO=OFF bash build.sh --test
```

This builds:
- `out/gpu/libkzsfgpu.so` — shadPS4 Vulkan GPU backend + FSR 3.1 / TAA upscaler + ImGui overlay
- `out/kzsf-probe` — native PS4 loader, HLE runtime, and Killzone hooks
- `out/kzsf-gpu-capabilities` — GPU capability probe
- `out/renderer-stability-toggles.txt` — default renderer stability toggles

## Launch

```bash
./Launch-Killzone.sh
```

Select your decrypted `CUSA00190` (01.81) folder on **Home** and press **PLAY GAME**. First-time setup prepares `out/boot-linked.bin`, `out/content.bin`, and `out/prepared-game.json` automatically without modifying your game dump.

## Online / Multiplayer Note

Like the upstream Windows fork (`pearlxcore/KillzoneShadowFall-PC`), this port is **offline single-player only**: `src/runtime_services.c` stubs PSN and NetCtl as signed-out/offline with local socket bookkeeping only (official PS4 servers shut down in 2022). All runtime/HLE interfaces stay compatible with upstream if LAN or community multiplayer support is added later.
