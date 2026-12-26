#include <math.h>
#include "openvml_kernel.h"
#include "simd_tanhd_avx.h"
//#include "simd_function.h"

void KERNEL_NAME(VMLLONG n, VML_FLOAT * a, VML_FLOAT * b, VML_FLOAT * y, VML_FLOAT * z, VML_FLOAT * other_params) {
    unsigned int m = n >> 2;
    unsigned int j = 0;
    unsigned int k = n & 3;
    unsigned int l = n & (~3);

    for (; j + 1 < m; j += 2) {
        v4sd s0 = _mm256_loadu_pd(a + 4 * j);
        v4sd s1 = _mm256_loadu_pd(a + 4 * j + 4);
        v4sd t0 = simd_tanh4d(s0);
        v4sd t1 = simd_tanh4d(s1);
        _mm256_storeu_pd(y + 4 * j, t0);
        _mm256_storeu_pd(y + 4 * j + 4, t1);
    }

    for (; j < m; j++) {
        v4sd src = _mm256_loadu_pd(a + 4 * j);
        v4sd tem = simd_tanh4d(src);
        _mm256_storeu_pd(y + 4 * j, tem);
    }

    for (j = 0; j < k; j++) {
        y[j + l] = tanh(a[j + l]);
    }
}
