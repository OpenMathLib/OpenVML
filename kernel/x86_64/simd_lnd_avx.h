#include "simd_map.h"
#include "simd_const.h"
#include "simd_polevld.h"
#include "simd_frexpd.h"

static ALIGN32_BEG double ln_const1[4] ALIGN32_END = {
	2.121944400546905827679e-4, 2.121944400546905827679e-4,
	2.121944400546905827679e-4, 2.121944400546905827679e-4
};

static ALIGN32_BEG double ln_const2[4] ALIGN32_END = { 0.693359375, 0.693359375, 0.693359375, 0.693359375 };

static ALIGN32_BEG double ln_p[24] ALIGN32_END = { 
	1.01875663804580931796E-4, 1.01875663804580931796E-4, 1.01875663804580931796E-4, 1.01875663804580931796E-4, 
	4.97494994976747001425E-1, 4.97494994976747001425E-1, 4.97494994976747001425E-1, 4.97494994976747001425E-1,
	4.70579119878881725854E0, 4.70579119878881725854E0, 4.70579119878881725854E0, 4.70579119878881725854E0,
	1.44989225341610930846E1, 1.44989225341610930846E1, 1.44989225341610930846E1, 1.44989225341610930846E1,
	1.79368678507819816313E1, 1.79368678507819816313E1, 1.79368678507819816313E1, 1.79368678507819816313E1,
	7.70838733755885391666E0, 7.70838733755885391666E0, 7.70838733755885391666E0, 7.70838733755885391666E0
};

static ALIGN32_BEG double ln_q[20] ALIGN32_END = {
    1.12873587189167450590E1, 1.12873587189167450590E1, 1.12873587189167450590E1, 1.12873587189167450590E1, 
	4.52279145837532221105E1, 4.52279145837532221105E1, 4.52279145837532221105E1, 4.52279145837532221105E1,
	8.29875266912776603211E1, 8.29875266912776603211E1, 8.29875266912776603211E1, 8.29875266912776603211E1,
    7.11544750618563894466E1, 7.11544750618563894466E1, 7.11544750618563894466E1, 7.11544750618563894466E1, 
	2.31251620126765340583E1, 2.31251620126765340583E1, 2.31251620126765340583E1, 2.31251620126765340583E1
};

static ALIGN32_BEG double ln_r[12] ALIGN32_END = {
	-7.89580278884799154124E-1, -7.89580278884799154124E-1, -7.89580278884799154124E-1, -7.89580278884799154124E-1,
	1.63866645699558079767E1,1.63866645699558079767E1, 1.63866645699558079767E1,1.63866645699558079767E1,
    -6.41409952958715622951E1, -6.41409952958715622951E1, -6.41409952958715622951E1, -6.41409952958715622951E1
};

static ALIGN32_BEG double ln_s[12] ALIGN32_END = {
    -3.56722798256324312549E1, -3.56722798256324312549E1, -3.56722798256324312549E1, -3.56722798256324312549E1,
	3.12093766372244180303E2, 3.12093766372244180303E2, 3.12093766372244180303E2, 3.12093766372244180303E2,
	-7.69691943550460008604E2, -7.69691943550460008604E2, -7.69691943550460008604E2, -7.69691943550460008604E2
};

static ALIGN32_BEG unsigned short ln_vnan[16] ALIGN32_END = {
	0xffff,0xffff,0xffff,0x7fff,0xffff,0xffff,0xffff,0x7fff,
	0xffff,0xffff,0xffff,0x7fff,0xffff,0xffff,0xffff,0x7fff
};

static ALIGN32_BEG unsigned short ln_minus_inf[16] ALIGN32_END = {
	0x0,0x0,0x0,0xfff0,0x00,0x00,0x0,0xfff0,
	0x0,0x0,0x0,0xfff0,0x00,0x00,0x0,0xfff0
};

static ALIGN32_BEG double ln_sqrt[4] ALIGN32_END = {
	7.07106781186547524401E-1,7.07106781186547524401E-1,
	7.07106781186547524401E-1,7.07106781186547524401E-1
};

static ALIGN32_BEG unsigned short ln_inf[16] ALIGN32_END = {
	0x00,0x00,0x0,0x7ff0,0x00,0x00,0x0,0x7ff0,
	0x00,0x00,0x0,0x7ff0,0x00,0x00,0x0,0x7ff0
};

static ALIGN32_BEG double ln_2p0[4] ALIGN32_END = {2.0,2.0, 2.0, 2.0};
static ALIGN32_BEG double ln_minus_2p0[4] ALIGN32_END = {-2.0,-2.0,-2.0,-2.0};
static ALIGN32_BEG double ln_0p5[4] ALIGN32_END = {0.5, 0.5, 0.5, 0.5};
static ALIGN32_BEG double ln_1p0[4] ALIGN32_END = {1.0, 1.0, 1.0, 1.0};

static inline v4sd simd_ln4d(const v4sd a)
{
    v4sd temp0d;
    v4sd temp1d;
    v4sd temp2d;
    v4sd temp3d;
    v4sd temp4d;
    v4sd temp5d;
    v4sd temp6d;
    v4sd tempef;
    v4sd tempz;
    v4sd temp2dz;
    v4sd src = a;

    temp0d = simd_cmpeqd(src, src);
    temp1d = simd_cmpeqd(src, *(v4sd *) ln_inf);

    temp2d = simd_cmpled(src, simd_zerod);
    temp3d = simd_cmpeqd(src, simd_zerod);
    temp2dz = _mm256_blendv_pd(*(v4sd *) ln_vnan, *(v4sd *) ln_minus_inf, temp3d);

    // x = frexp(x, &e);
    src = simd_frexpd_expd(src, &tempef);

    // e < -2 || e > 2
    temp3d = simd_ord(simd_cmpltd(*(v4sd *) ln_2p0, tempef),
                      simd_cmpltd(tempef, *(v4sd *) ln_minus_2p0));

    temp4d = simd_cmpltd(src, *(v4sd *) & ln_sqrt);
    temp5d = simd_subd(tempef, *(v4sd *) & ln_1p0);
    tempef = _mm256_blendv_pd(tempef, temp5d, temp4d);

    int branch_mask = _mm256_movemask_pd(temp3d);
    if (branch_mask == 0xF) {
        temp5d = simd_subd(src, *(v4sd *) ln_0p5);
        temp6d = simd_subd(temp5d, *(v4sd *) ln_0p5);
        v4sd tempz1 = _mm256_blendv_pd(temp6d, temp5d, temp4d);
        temp5d = simd_addd(simd_muld(*(v4sd *) ln_0p5, src), *(v4sd *) ln_0p5);
        temp6d = simd_addd(simd_muld(*(v4sd *) ln_0p5, tempz1), *(v4sd *) ln_0p5);

        v4sd tempy = _mm256_blendv_pd(temp5d, temp6d, temp4d);
        v4sd tempx = simd_divd(tempz1, tempy);
        tempz1 = simd_muld(tempx, tempx);

        tempz1 = simd_muld(tempx, simd_divd(simd_muld(tempz1, simd_polevld(tempz1, (v4sd *) ln_r, 2)),
                                            simd_p1evld(tempz1, (v4sd *) ln_s, 3)));
        tempz1 = simd_subd(tempz1, simd_muld(tempef, *(v4sd *) ln_const1));
        tempz1 = simd_addd(tempz1, tempx);
        tempz = simd_addd(tempz1, simd_muld(tempef, *(v4sd *) ln_const2));
    } else if (branch_mask == 0) {
        v4sd tempx = _mm256_blendv_pd(
            simd_subd(src, *(v4sd *) ln_1p0),
            simd_subd(simd_muld(src, *(v4sd *) ln_2p0), *(v4sd *) ln_1p0),
            temp4d);

        v4sd tempz2 = simd_muld(tempx, tempx);
        v4sd tempy = simd_muld(tempx, simd_divd(simd_muld(tempz2, simd_polevld(tempx, (v4sd *) ln_p, 5)),
                                                simd_p1evld(tempx, (v4sd *) ln_q, 5)));

        temp5d = simd_cmpeqd(tempef, simd_zerod);
        tempy = _mm256_blendv_pd(simd_subd(tempy, simd_muld(tempef, *(v4sd *) ln_const1)), tempy, temp5d);

        tempy = simd_subd(tempy, simd_muld(tempz2, *(v4sd *) ln_0p5));
        tempz2 = simd_addd(tempy, tempx);
        tempz = _mm256_blendv_pd(simd_addd(tempz2, simd_muld(tempef, *(v4sd *) ln_const2)), tempz2, temp5d);
    } else {
        temp5d = simd_subd(src, *(v4sd *) ln_0p5);
        temp6d = simd_subd(temp5d, *(v4sd *) ln_0p5);
        v4sd tempz1 = _mm256_blendv_pd(temp6d, temp5d, temp4d);
        temp5d = simd_addd(simd_muld(*(v4sd *) ln_0p5, src), *(v4sd *) ln_0p5);
        temp6d = simd_addd(simd_muld(*(v4sd *) ln_0p5, tempz1), *(v4sd *) ln_0p5);

        v4sd tempy = _mm256_blendv_pd(temp5d, temp6d, temp4d);
        v4sd tempx = simd_divd(tempz1, tempy);
        tempz1 = simd_muld(tempx, tempx);

        tempz1 = simd_muld(tempx, simd_divd(simd_muld(tempz1, simd_polevld(tempz1, (v4sd *) ln_r, 2)),
                                            simd_p1evld(tempz1, (v4sd *) ln_s, 3)));
        tempz1 = simd_subd(tempz1, simd_muld(tempef, *(v4sd *) ln_const1));
        tempz1 = simd_addd(tempz1, tempx);
        tempz1 = simd_addd(tempz1, simd_muld(tempef, *(v4sd *) ln_const2));

        tempx = _mm256_blendv_pd(
            simd_subd(src, *(v4sd *) ln_1p0),
            simd_subd(simd_muld(src, *(v4sd *) ln_2p0), *(v4sd *) ln_1p0),
            temp4d);

        v4sd tempz2 = simd_muld(tempx, tempx);
        tempy = simd_muld(tempx, simd_divd(simd_muld(tempz2, simd_polevld(tempx, (v4sd *) ln_p, 5)),
                                           simd_p1evld(tempx, (v4sd *) ln_q, 5)));

        temp5d = simd_cmpeqd(tempef, simd_zerod);
        tempy = _mm256_blendv_pd(simd_subd(tempy, simd_muld(tempef, *(v4sd *) ln_const1)), tempy, temp5d);

        tempy = simd_subd(tempy, simd_muld(tempz2, *(v4sd *) ln_0p5));
        tempz2 = simd_addd(tempy, tempx);
        tempz2 = _mm256_blendv_pd(simd_addd(tempz2, simd_muld(tempef, *(v4sd *) ln_const2)), tempz2, temp5d);

        tempz = _mm256_blendv_pd(tempz2, tempz1, temp3d);
    }

    tempz = _mm256_blendv_pd(tempz, temp2dz, temp2d);
    tempz = _mm256_blendv_pd(tempz, src, temp1d);
    tempz = _mm256_blendv_pd(*(v4sd *) ln_vnan, tempz, temp0d);

    return tempz;
}
