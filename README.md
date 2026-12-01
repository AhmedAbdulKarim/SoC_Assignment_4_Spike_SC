## Spike ISS + SystemC (1 GHz) Cache Miss Profiling

- **Student:** Ahmed Abdul Karim (g202520990)
- **Course:** COE 661
- **Public GitHub Repository:** 
https://github.com/AhmedAbdulKarim/SoC_Assignment_4_Spike_SC

#### 1. Reproduction Instructions

All dependencies (Ubuntu 22.04, Accellera SystemC 3.0.2 with C++20, `riscv-gnu-toolchain`, `riscv-pk`, patched Spike ISS, MESS `ptr_chase`, and Python plotting libraries) are packaged inside a single `Dockerfile`.

  
#### Commands
```
# 1. Clone the public repository
git clone https://github.com/AhmedAbdulKarim/SoC_Assignment_4_Spike_SC.git
cd SoC_Assignment_4_Spike_SC

# 2. Build the self-contained Docker image
docker build -t soc-a4-spike-sc .

# 3. Run the 1 GHz simulation and generate the histogram into ./repro_out
# Linux / macOS:
docker run --rm -v "$(pwd)/repro_out":/output soc-a4-spike-sc

# Windows Command Prompt:
docker run --rm -v "%cd%\repro_out":/output soc-a4-spike-sc
```

- **Outputs written to `./repro_out/`:**
    - `cache_misses.log`: timestamped cache miss trace (`D$ <read|write> miss 0x<addr> <time_ns>`).
    - `inter_cache_miss_histogram.png`: inter-cache-miss time histogram matching the reported results.

#### 2. Implementation Summary
- Modified Spike ISS for instruction stepping instead of looping. Also, for capturing the timestamp of the cache miss.
- MESS benchmark cross-compiled for Spike RISC-V pk, system calls requiring full linux kernel (mmap, perf) removed.
- SystemC file that runs the instruction-stepping simulation of Spike at 1 GHz
- Python file that generates the histogram from the cache miss log.


### 3. Results

Running the container with the default 32 KB L1 data cache (`64:8:64` — 64 sets, 8 ways, 64 B lines) produces the following metrics:

| **Metric**                                           | **Measured Value**                       |
| ---------------------------------------------------- | ---------------------------------------- |
| Clock Frequency / Step Granularity                   | 1 GHz (`1 ns` / instruction)             |
| MESS Pointer-Chase Kernel (`rdcycle` / `rdinstret`)  | `40,310` cycles / `40,310` instructions  |
| Total Single-Stepped Instructions (`pk` + benchmark) | 3157504 instructions (3157505 ns exit)   |
| L1 `D$` Read Accesses / Write Accesses               | 427491 / 317830                          |
| L1 `D$` Read Misses / Write Misses                   | 20757 / 6464 (27221 total logged misses) |
| L1 `D$` Writebacks / Overall Miss Rate               | 6751 / 3.652%                            |
| Mean Inter-Cache-Miss Time Δt                        | `116.00` cycles (ns)                     |



```
[SystemC] Starting 1 GHz single-step simulation of ./ptr_chase_rv (D$=64:8:64)...
cycles: 40310  insts: 40310
Done walking!
[SystemC] Starting 1 GHz single-step simulation of ./ptr_chase_rv (D$=64:8:64)...
[SystemC] Target exited at 3157505 ns (total single-stepped instructions: 3157504)
D$ Read Misses:           20757
D$ Write Misses:          6464
D$ Miss Rate:             3.652%
Total misses: 27221 | Mean dt: 116.00 cycles | Saved: /output/inter_cache_miss_histogram.png
```

#### 4. Inter-Cache-Miss Time Histogram & Analysis

![Inter-Cache-Miss Time Histogram](results/inter_cache_miss_histogram.png)
