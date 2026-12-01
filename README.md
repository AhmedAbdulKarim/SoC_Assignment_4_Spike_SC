# SoC Assignment 4: Spike ISS + SystemC (1 GHz) Cache-Miss Profiling

Self-contained Docker build that integrates the Spike RISC-V ISS (`riscv-isa-sim`) as a C++ library inside a 1 GHz (`1 ns` period) Accellera SystemC 3.0.2 module, single-steps the MESS `ptr_chase` benchmark under RISC-V Proxy Kernel (`pk`), logs L1 data cache (`D$`) miss timestamps from `cachesim.cc`, and plots the inter-cache-miss time histogram.

## Quick Reproduction (2 Commands)

```bash
# 1. Build the self-contained image
docker build -t soc-a4-spike-sc .

# 2. Run the 1 GHz co-simulation and write outputs to ./repro_out
# Linux / macOS:
docker run --rm -v "$(pwd)/repro_out":/output soc-a4-spike-sc

# Windows Command Prompt:
docker run --rm -v "%cd%\repro_out":/output soc-a4-spike-sc
```

Outputs written to `./repro_out/`:
* `cache_misses.log` — raw `D$` miss trace (`D$ <read|write> miss 0x<addr> <time_ns>`).
* `inter_cache_miss_histogram.png` — normalized inter-cache-miss histogram with fitted memoryless exponential overlay.

## Repository Structure
* `Dockerfile` — End-to-end environment, Spike patching/build, MESS cross-compilation, and SystemC simulator build.
* `run_repro.sh` — Entrypoint script executing `sc_spike` and `plot_histogram.py`.
* `spike_patch/` — Pinned Spike commit (`7df94dc089650d157b48cfb2f6bf935166fc6124`), `spike_changes.patch`, and copies of the 6 modified Spike files (`htif.h`, `htif.cc`, `sim.h`, `sim.cc`, `cachesim.h`, `cachesim.cc`).
* `sim/` — SystemC 1 GHz wrapper (`sc_main.cpp`), C++17 Spike bridge (`spike_bridge.h`, `spike_bridge.cpp`), `Makefile`, and plotting script (`plot_histogram.py`).
* `mess/` — Spike-compatible MESS `ptr_chase` source (`ptr_chase_spike.c`, `arraygen.c`, `loop_template.h`).
* `results/` — Reference `inter_cache_miss_histogram.png`.
