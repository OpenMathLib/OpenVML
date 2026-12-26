#include <math.h>
#include "openvml_kernel.h"
#include "simd_expd_avx.h"
//#include "simd_function.h"

void KERNEL_NAME(VMLLONG n, VML_FLOAT * a, VML_FLOAT * b, VML_FLOAT * y, VML_FLOAT * z, VML_FLOAT * other_params) {
    unsigned int m = n >> 2;
    unsigned int k = n & 3, j = 0;
    unsigned int l = n & (~3);

    for (; j + 3 < m; j += 4) {
        v4sd s0 = _mm256_loadu_pd(a + 4 * j);
        v4sd s1 = _mm256_loadu_pd(a + 4 * j + 4);
        v4sd s2 = _mm256_loadu_pd(a + 4 * j + 8);
        v4sd s3 = _mm256_loadu_pd(a + 4 * j + 12);
        v4sd t0 = simd_exp4d(s0);
        v4sd t1 = simd_exp4d(s1);
        v4sd t2 = simd_exp4d(s2);
        v4sd t3 = simd_exp4d(s3);
        _mm256_storeu_pd(y + 4 * j, t0);
        _mm256_storeu_pd(y + 4 * j + 4, t1);
        _mm256_storeu_pd(y + 4 * j + 8, t2);
        _mm256_storeu_pd(y + 4 * j + 12, t3);
    }

    for (; j < m; j++) {
        v4sd src = _mm256_loadu_pd(a + 4 * j);
        v4sd tem = simd_exp4d(src);
        _mm256_storeu_pd(y + 4 * j, tem);
    }

    for (j = 0; j < k; j++) {
        y[j + l] = exp(a[j + l]);
    }
}
