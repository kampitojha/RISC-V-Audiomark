#include <stdint.h>
#include <riscv_vector.h>
#include "q15_axpy.h"

// Scalar Reference Implementation
// Design Choice: implementing a standard Q15 multiply with rounding to nearest (biased up)
// which generally corresponds to RISC-V vxrm=0 (RNU) behavior for vsmul.
// vsmul performs (a*b) >> 15 with rounding and saturation.
// Then we add a[i] and saturate.

static int16_t sat_q15(int32_t x) {
    if (x > 32767) return 32767;
    if (x < -32768) return -32768;
    return (int16_t)x;
}

// Emulate vsmul behavior with vxrm=0 (round to nearest, ties to max magnitude? closely matches adding 0x4000)
// The RISC-V spec for vsmul (SEW=16):
// result = ( (val1 * val2) + rounding_const ) >> 15
// For vxrm=0 (RNU), rounding_const is 2^(14) = 16384.
static int16_t q15_mul(int16_t x, int16_t y) {
    int32_t prod = (int32_t)x * (int32_t)y;
    prod += 16384; 
    prod >>= 15;
    return sat_q15(prod);
}

void q15_axpy_scalar(const int16_t *a, const int16_t *b, int16_t *y, int n, int16_t alpha) {
    for (int i = 0; i < n; i++) {
        int16_t product = q15_mul(alpha, b[i]);
        int32_t sum = (int32_t)a[i] + (int32_t)product;
        y[i] = sat_q15(sum);
    }
}

// RISC-V Vector Implementation
void q15_axpy_rvv(const int16_t *a, const int16_t *b, int16_t *y, int n, int16_t alpha) {
    // Set vector length based on n and SEW=16
    // vsetvl handles the loop strip-mining
    
    // We assume vxrm is set to 0 (RNU) by default or the caller. 
    // If needed, we could set it: asm volatile("csrwi vxrm, 0");
    
    // Broadcast alpha to a vector register?
    // Actually, vsmul.vx can take scalar alpha directory. Note that intrinsics might expect inputs in registers.
    
    size_t vl;
    for (; n > 0; n -= vl, a += vl, b += vl, y += vl) {
        // Calculate the vector length for this iteration
        // e16 = element width 16 bits
        // m4 = LMUL setting (Logic Multiplier). 
        // Using a larger LMUL (like m8 or m4) allows processing more elements per instruction, amortizing loop overhead.
        // However, high LMUL increases register pressure.
        // Let's choose m8 for maximum throughput if registers allow (we only need few vectors).
        // v_b (m8), v_a (m8), v_res (m8). 3*8 = 24 registers. Fits in 32.
        
        vl = __riscv_vsetvl_e16m8(n);

        // Load b[i..i+vl]
        vint16m8_t v_b = __riscv_vle16_v_i16m8(b, vl);

        // Load a[i..i+vl]
        vint16m8_t v_a = __riscv_vle16_v_i16m8(a, vl);

        // Compute alpha * b[i]
        // vsmul.vx: saturating multiply high with rounding
        // alpha is scalar. 
        vint16m8_t v_prod = __riscv_vsmul_vx_i16m8(v_b, alpha, __RISCV_VXRM_RNU, vl);

        // Compute a[i] + prod
        // vsadd.vv: saturating add
        vint16m8_t v_res = __riscv_vsadd_vv_i16m8(v_a, v_prod, vl);

        // Store result
        __riscv_vse16_v_i16m8(y, v_res, vl);
    }
}
