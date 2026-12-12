# KAIROS

**v0.1.0 Public Preview · Windows x64 · Source release**

KAIROS is ZALGON Entertainment’s unofficial Windows port of the Switch 2 edition of *The Legend of Zelda: Ocarina of Time*. It recompiles a supported dump from your own copy into a native PC build with a Vulkan renderer. Game files stay on your PC.

## Features

- **Windows Builder** with source validation, automatic hardware detection, memory-aware compilation and separate build and install folders.
- **Vulkan renderer** with texture and render-target cache tuning for memory-constrained GPUs, plus frame-time and VRAM diagnostics.
- **Port settings** with graphics presets from Very Low to Ultra, an advanced view and a GPU-aware upscaler recommendation. The Builder and menu support English, German, French, Spanish, Italian and Arabic. Some detailed help remains in English.
- **Controller support** with prompt selection, synchronized dual-motor rumble and timestamped SDL3 motion input.

## Build and play on Windows

Use Windows 10 or 11 x64, an AVX2-capable processor and a Vulkan-capable GPU. Allow about **60 GB of free storage** across the game and build folders. The preview was tested on NVIDIA. Driver and shader compatibility can vary by GPU.

1. Prepare a supported `.nup` from your own copy. The Builder checks program ID `0400486024DEC000`, update `v131072` and build `e0f3ccfa`.
2. Install Python and LLVM-MinGW UCRT x64. Prepare the Vulkan headers, SPIR-V headers, Vulkan Memory Allocator, SDL3 runtime and FFmpeg development files described in the [Windows developer setup](engine/CONTRIBUTING.md#windows-from-the-command-line). Set `HOOKSHOT_MINGW` to the compiler folder and `RX_CPM` to your dependency cache.
3. From the repository root, install the Python packages and check the toolchain.

   ```powershell
   python -m pip install lz4 numpy capstone "unicorn>=2.1,<2.2" zstandard
   python -m pip install -r engine/nx2/prompt_requirements.txt
   $env:HOOKSHOT_MINGW = 'E:\Tools\llvm-mingw'
   $env:RX_CPM = 'E:\Tools\cpm'
   python -I engine/nx2/make_game.py --check-tools --work 'F:\KAIROS-build'
   ```

4. Build the game. Change the paths to match your local files, then open `KAIROS.exe` in the output folder.

   ```powershell
   python -I engine/nx2/make_game.py --nup 'F:\Games\your-copy.nup' --out 'E:\Games\KAIROS' --work 'F:\KAIROS-build'
   ```

To use the graphical Builder, install the .NET 8 SDK and publish it from the checkout. Open `KAIROS-Builder.exe` from the generated `bin/KAIROS-Preview` folder, select your `.nup` and choose **Build KAIROS**. Keep the published folder inside `engine/builder/HookshotBuilder` so it can locate the source tools.

```powershell
Push-Location engine/builder/HookshotBuilder
dotnet publish -c Release -r win-x64 --self-contained true -p:AssemblyName=KAIROS-Builder -o bin/KAIROS-Preview
Pop-Location
```

DLSS and the AMD FSR 4 runtime are optional. The Builder offers the relevant downloads and licenses. Their availability depends on the active GPU, driver and locally installed runtime.

## Benchmarks

These are historical A/B measurements of the hot-buffer mirror policy on a **Quadro RTX 3000 6 GB**, **Core i9-10885H** and **64 GB RAM**, with Frame Generation disabled. Each row covers a 12-second settled gameplay window. The comparison used the same route and graphics settings for both sides of each test.

| Scene and graphics mode | Average FPS before | Average FPS with policy | 1% low before | 1% low with policy |
|---|---:|---:|---:|---:|
| Inside the Deku Tree, native 1080p | 26.9 | 33.7 | 13.9 | 15.5 |
| Kokiri Forest, native 1080p | 23.0 | 24.6 | 13.9 | 17.6 |
| Hyrule Field, native 1080p | 30.4 | 33.2 | 18.3 | 20.4 |
| Inside the Deku Tree, DLSS Quality | 29.8 | 34.4 | 17.4 | 17.9 |
| Kakariko Village, DLSS Quality | 23.4 | 23.7 | 16.3 | 13.8 |

The DLSS runs used 2048 × 1152 output at 67% scene resolution. The Kakariko result illustrates the variation in frame pacing across scenes. Sustained performance and the exact tagged build still need separate measurements.

For project changes, see the [changelog](CHANGELOG.md). For architecture and testing, see the [development guide](engine/docs/development.md).

## Credits and license

KAIROS is maintained by **ZALGON Entertainment**. This preview includes KAIROS modifications current as of December 12, 2026.

Contains code from HeyListen by Sacrappy (https://github.com/Sacrappy/HeyListen), licensed under the GNU GPL version 3 or later.

HeyListen is based on **Hookshot** by NotRexed and the Hookshot contributors. KAIROS also carries inherited work from Longshot, Eden, suyu and the other contributors listed in the [full upstream credits](docs/UPSTREAM_CREDITS.md). Thanks to the maintainers of the compilers, Vulkan tools, fonts and controller libraries used by the port.

**Sprint with L3** is based on Longshot work by llun, kendowashere and thegrandao.

Controller icons use [Kenney Input Prompts](https://kenney.nl/assets/input-prompts), distributed under CC0.

```text
Hookshot:  Copyright (C) 2026 NotRexed and the Hookshot contributors
HeyListen: Copyright (C) 2026 Sacrappy and the HeyListen contributors
```

KAIROS source is available under [GPL-3.0-or-later](LICENSE), with the [HeyListen attribution term under GPLv3 section 7(b)](ADDITIONAL-TERMS.md). Third-party components retain their individual licenses and notices. [Third-party notices](THIRD_PARTY_NOTICES.md)
