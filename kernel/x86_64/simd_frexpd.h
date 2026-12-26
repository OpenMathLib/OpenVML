#ifndef _SIMD_FREXP_H_
#define _SIMD_FREXP_H_

#include "simd_const.h"
#include "simd_map.h"

static ALIGN32_BEG short frexp_7ff[16] ALIGN32_END = {
    0x0000, 0x0000, 0x0000, 0x7ff0, 0x0000, 0x0000, 0x0000, 0x7ff0,
    0x0000, 0x0000, 0x0000, 0x7ff0, 0x0000, 0x0000, 0x0000, 0x7ff0
};

static ALIGN32_BEG double frexp_2p0[4] ALIGN32_END = { 2.0, 2.0, 2.0, 2.0 };

static ALIGN32_BEG unsigned short frexp_800f[16] ALIGN32_END = {
    0xffff, 0xffff, 0xffff, 0x800f, 0xffff, 0xffff, 0xffff, 0x800f,
    0xffff, 0xffff, 0xffff, 0x800f, 0xffff, 0xffff, 0xffff, 0x800f
};

static ALIGN32_BEG unsigned short frexp_3fe0[16] ALIGN32_END = {
    0x0, 0x0, 0x0, 0x3fe0, 0x0, 0x0, 0x0, 0x3fe0,
    0x0, 0x0, 0x0, 0x3fe0, 0x0, 0x0, 0x0, 0x3fe0
};

static ALIGN32_BEG int ldexp_7ff[8] ALIGN32_END = {
    0x00000000, 0x7ff00000, 0x00000000, 0x7ff00000,
    0x00000000, 0x7ff00000, 0x00000000, 0x7ff00000
};

static ALIGN32_BEG unsigned short ldexp_inv_8fff0[16] ALIGN32_END = {
    0x0, 0x0, 0x0, 0xfff0, 0x0, 0x0, 0x0, 0xfff0,
    0x0, 0x0, 0x0, 0xfff0, 0x0, 0x0, 0x0, 0xfff0
};

static ALIGN32_BEG unsigned short ldexp_8fff0[16] ALIGN32_END = {
    0xffff, 0xffff, 0xffff, 0xf, 0xffff, 0xffff, 0xffff, 0xf,
    0xffff, 0xffff, 0xffff, 0xf, 0xffff, 0xffff, 0xffff, 0xf
};

static ALIGN32_BEG int frexp_ffff[8] ALIGN32_END = {
    0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff,
    0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff
};

static ALIGN32_BEG int frexp_1022[8] ALIGN32_END = {
    1022, 1022, 1022, 1022,
    1022, 1022, 1022, 1022
};

static ALIGN32_BEG int frexp_zero[8] ALIGN32_END = { 0, 0, 0, 0, 0, 0, 0, 0 };

static inline v4sd simd_frexpd(const v4sd mx, v8si * pmw2)
{
    v4sd tempcmp = simd_cmpeqd(mx, simd_zerod);
    v4sd mant = simd_ord(simd_andd(mx, *(v4sd *) frexp_800f), *(v4sd *) frexp_3fe0);
    v4sd y = simd_andnotd(tempcmp, mant);

    v8si e = simd_andw(_mm256_castpd_si256(mx), *(v8si *) ldexp_7ff);
    e = simd_srliw(e, 20);
    e = simd_subw(e, *(v8si *) frexp_1022);
    *pmw2 = simd_andnotw(_mm256_castpd_si256(tempcmp), e);

    return y;
}

static inline v4sd simd_frexpd_expd(const v4sd mx, v4sd * pexpd)
{
    v4sd tempcmp = simd_cmpeqd(mx, simd_zerod);
    v4sd mant = simd_ord(simd_andd(mx, *(v4sd *) frexp_800f), *(v4sd *) frexp_3fe0);
    v4sd y = simd_andnotd(tempcmp, mant);

    v8si e = simd_andw(_mm256_castpd_si256(mx), *(v8si *) ldexp_7ff);
    e = simd_srliw(e, 20);
    e = simd_subw(e, *(v8si *) frexp_1022);
    e = simd_andnotw(_mm256_castpd_si256(tempcmp), e);

    v4si lo = _mm256_castsi256_si128(e);
    v4si hi = _mm256_extractf128_si256(e, 1);
    v4si packed = _mm_castps_si128(_mm_shuffle_ps(_mm_castsi128_ps(lo),
                                                  _mm_castsi128_ps(hi),
                                                  _MM_SHUFFLE(3, 1, 3, 1)));
    *pexpd = _mm256_cvtepi32_pd(packed);

    return y;
}

static inline v4sd simd_ldexpd(const v4sd mx, const v8si mpw)
{
    v4sd temp0d = simd_cmpeqd(mx, simd_zerod);
    v8si mxi = _mm256_castpd_si256(mx);
    v8si temp0i = simd_andw(mxi, *(v8si *) ldexp_inv_8fff0);
    temp0i = simd_srliw(temp0i, 20);
    temp0i = simd_addw(temp0i, mpw);
    temp0i = simd_slliw(temp0i, 20);

    v8si yi = simd_orw(simd_andw(mxi, *(v8si *) & ldexp_8fff0),
                       simd_andw(temp0i, *(v8si *) ldexp_inv_8fff0));

    return simd_andnotd(temp0d, _mm256_castsi256_pd(yi));
}

#endif /* _SIMD_FREXP_H_ */
