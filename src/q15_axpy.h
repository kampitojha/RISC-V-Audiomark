#ifndef Q15_AXPY_H
#define Q15_AXPY_H

#include <stdint.h>

void q15_axpy_rvv(const int16_t *a, const int16_t *b, int16_t *y, int n, int16_t alpha);
void q15_axpy_scalar(const int16_t *a, const int16_t *b, int16_t *y, int n, int16_t alpha);

#endif
