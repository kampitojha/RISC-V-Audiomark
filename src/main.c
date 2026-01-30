#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include "q15_axpy.h"

// Helper to fill arrays with random data
void fill_random(int16_t *arr, int n) {
    for (int i = 0; i < n; i++) {
        arr[i] = (int16_t)(rand() % 65536 - 32768);
    }
}

int main() {
    int n = 1000;
    int16_t alpha = 20000; // Some Q15 value (~0.61)

    int16_t *a = malloc(n * sizeof(int16_t));
    int16_t *b = malloc(n * sizeof(int16_t));
    int16_t *y_ref = malloc(n * sizeof(int16_t));
    int16_t *y_rvv = malloc(n * sizeof(int16_t));

    srand(time(NULL));
    fill_random(a, n);
    fill_random(b, n);

    // Compute Reference
    printf("Running Scalar Reference...\n");
    q15_axpy_scalar(a, b, y_ref, n, alpha);

    // Compute RVV
    printf("Running RVV Implementation...\n");
    q15_axpy_rvv(a, b, y_rvv, n, alpha);

    // Verify
    int errors = 0;
    for (int i = 0; i < n; i++) {
        if (y_ref[i] != y_rvv[i]) {
            printf("Mismatch at %d: Ref %d != RVV %d\n", i, y_ref[i], y_rvv[i]);
            errors++;
            if (errors > 10) break;
        }
    }

    if (errors == 0) {
        printf("PASS: RVV implementation matches scalar reference bit-for-bit.\n");
    } else {
        printf("FAIL: Found mistakes.\n");
    }

    free(a);
    free(b);
    free(y_ref);
    free(y_rvv);

    return errors > 0 ? 1 : 0;
}
