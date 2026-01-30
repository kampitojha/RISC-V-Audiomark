# RISC-V Audiomark - Q15 AXPY Challenge

This repository contains an implementation of the `q15_axpy` function using RISC-V Vector (RVV) Intrinsics.

## Design Choices

### 1. Vector Length and LMUL

I chose `LMUL=8` (Logic Multiplier of 8) to maximize the number of elements processed per vector instruction.

- **Reasoning:** `q15_axpy` is a compute-dense kernel amenable to high throughput. Using `LMUL=8` reduces the loop overhead (instructions fetch/decode, `vsetvl` calls) by a factor of 8 compared to `LMUL=1`. This allows the processor to saturate its vector arithmetic units and memory bandwidth more effectively.
- **Trade-off:** Higher LMUL increases register pressure (consuming 8 vector registers per variable). Since the kernel only needs 3 vector variables (`a`, `b`, `product/result`), we use ~24 registers, which fits comfortably within the 32 architectural vector registers.

### 2. Fixed-Point Arithmetic (Q15)

The calculation requires `sat_q15(a[i] + alpha * b[i])`.

- **Instruction Selection:**
  - `vsmul.vx`: used for multiplication. It performs a "saturating multiply high". For Q15 (16-bit), this operation computes `(a * b) >> 15` with rounding. This maps perfectly to Q15 fixed-point multiplication where the product of two Q1.15 numbers results in a Q2.30 number, which needs to be right-shifted by 15 bits to return to Q1.15.
  - `__RISCV_VXRM_RNU` (Round-to-Nearest-Up): Selected as the rounding mode to provide standard arithmetic behavior, ensuring minimal error bias.
  - `vsadd.vv`: used for the addition `a[i] + product`. This instruction supports saturation content natively, handling the `sat_q15` requirement in hardware without costly conditional branches used in scalar code.

### 3. Scalar Reference

A scalar reference implementation `q15_axpy_scalar` is provided to verify correctness.

- It mimics the behavior of `vsmul` by performing `(x * y + rounding_constant) >> 15` followed by saturation.
- The rounding constant `16384` (0x4000) corresponds to `vxrm=0` (Round to Nearest Up).

## Performance Estimation (Back of the Envelope)

Assuming a RISC-V processor with `VLEN=128` (128-bit vector registers):

1.  **Scalar Code:**
    - Each element requires independent instructions: Load A, Load B, Mul, Shift, Add, Check Saturation (Branches/CMOV), Store.
    - Estimate: ~10-15 instructions per element.
    - Throughput: Limited by instruction issue width (usually 1 or 2 per cycle).

2.  **Vector Code (`LMUL=8`):**
    - `vsetvl` + Loop control overhead is amortized.
    - `VLMAX` for `SEW=16, LMUL=8` on `VLEN=128` is `(128/16) * 8 = 64` elements.
    - Key Loop Body: `vle16` (load), `vle16` (load), `vsmul`, `vsadd`, `vse16` (store). Total ~5 vector instructions.
    - These 5 instructions process **64 elements**.
    - Issue reduction: 64 elements / 5 instructions ≈ 12.8 elements/instruction.
    - Compare to Scalar: 1 element / 10 instructions ≈ 0.1 elements/instruction.
    - **Instruction Count Speedup:** ~120x reduction in instruction count.

3.  **Execution Latency:**
    - A 128-bit functional unit can process 8 elements (16-bit) per cycle.
    - Scalar processes 1 per cycle.
    - Theoretical Datapath Speedup: **8x**.
    - The scalar version also suffers from saturation logic overhead (branches/cmovs), which vector units handle for free.
    - **Expected Speedup:** **8x - 16x** depending on memory bandwidth and precise microarchitecture.

## Build and Run

### Prerequisites

- RISC-V GNU Toolchain (`riscv64-unknown-elf-gcc`)
- QEMU or Spike Simulator (`qemu-riscv64` or `spike`)

### Instructions

1.  **Build:**
    ```bash
    make
    ```
2.  **Run with Spike:**
    ```bash
    make run
    ```
    _Output should confirm "PASS: RVV implementation matches scalar reference bit-for-bit."_
