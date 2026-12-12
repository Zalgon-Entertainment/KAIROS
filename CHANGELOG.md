# Changelog

## v0.1.0 Public Preview

The first KAIROS source preview builds a Windows PC version locally from a supported game dump.

### Added

- KAIROS Windows Builder with hardware detection, memory-aware compiler parallelism, separate game and build folders, and a free-space check.
- Six interface languages in the Builder and port menu, with a right-to-left Arabic layout in the Builder.
- A simplified graphics page with presets from Very Low to Ultra, an optional advanced view, and an upscaler recommendation based on the active Vulkan device.
- KAIROS Windows executable metadata, a pixel-art application icon, and the ZALGON Entertainment launch screen.
- Controller prompt selection, including Steam Controller, and Vulkan frame traces with driver-reported VRAM budget measurements.

### Changed

- Vulkan replay uses smaller render-target allocation blocks and bounds selected caches on memory-constrained GPUs. The Quadro RTX 3000 policy limits the hot-buffer mirror budget to 1 GiB when the automatic mode applies.
- Rumble updates submit the two sides of a game vibration batch together. SDL3 motion input uses the time between distinct sensor reports when those timestamps are available.
- The renderer's own frame-interpolation fallback uses current pixels for regions with low motion confidence.
- The source preview checks tools before compiling, uses KAIROS updates for the game, and builds updates from the local checkout in the source Builder.

### Preview coverage

- Windows Vulkan and the Builder were exercised on a Quadro RTX 3000 with 6 GB VRAM. [Benchmarks and test conditions](README.md#benchmarks) describe earlier development runs.
- The release includes the full [upstream credits](docs/UPSTREAM_CREDITS.md), [license](LICENSE), [additional attribution terms](ADDITIONAL-TERMS.md), and [third-party notices](THIRD_PARTY_NOTICES.md).
