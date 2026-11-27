#include "IIR_filter.h"
#pragma GCC optimize ("O0")

//=====================================================================
void IIR_calc_coeff_f32(arm_iir_instance_f32 *S, uint16_t numStages, float32_t fc, float32_t fe) {
    float32_t *coefficients = S->coef;
    float32_t cutoff_freq = fc;
    double fs = fe;
    double Ts = 1 / fs;
    int Q = 1;

    // Stage 0 coefficients
    double S0_a0 = 1.0;
    double S0_a1 = 0;
    double S0_a2 = 0;
    double S0_b0 = 1.0;
    double S0_b1 = 0.765367 / Q;
    double S0_b2 = 1.0;

    // Stage 1 coefficients
    double S1_a0 = 1.0;
    double S1_a1 = 0;
    double S1_a2 = 0;
    double S1_b0 = 1.0;
    double S1_b1 = 1.847759 / Q;
    double S1_b2 = 1.0;

    //==============================================
    // TRAITEMENT STAGE 0
    //==============================================
    double a0 = S0_a0;
    double a1 = S0_a1;
    double a2 = S0_a2;
    double b0 = S0_b0;
    double b1 = S0_b1;
    double b2 = S0_b2;

    // prewarp(a0, a1, a2)
    double wa = 2.0 * fs * tan(PI * cutoff_freq / fs);
    a2 = a2 / (wa * wa);
    a1 = a1 / wa;

    // prewarp(b0, b1, b2)
    b2 = b2 / (wa * wa);
    b1 = b1 / wa;

    double ad = 4.0 * a2 * fs * fs + 2.0 * a1 * fs + a0;
    double bd = 4.0 * b2 * fs * fs + 2.0 * b1 * fs + b0;
    double k = ad / bd;
    double S0_beta1 = (2.0 * b0 - 8.0 * b2 * fs * fs) / bd;
    double S0_beta2 = (4.0 * b2 * fs * fs - 2.0 * b1 * fs + b0) / bd;
    double S0_alpha1 = (2.0 * a0 - 8.0 * a2 * fs * fs) / ad;
    double S0_alpha2 = (4.0 * a2 * fs * fs - 2.0 * a1 * fs + a0) / ad;

    //==============================================
    // TRAITEMENT STAGE 1
    //==============================================
    a0 = S1_a0;
    a1 = S1_a1;
    a2 = S1_a2;
    b0 = S1_b0;
    b1 = S1_b1;
    b2 = S1_b2;

    // prewarp(a0, a1, a2, fc, fs)
    wa = 2.0 * fs * tan(PI * fc / fs);
    a2 = a2 / (wa * wa);
    a1 = a1 / wa;

    // prewarp(b0, b1, b2, fc, fs)
    b2 = b2 / (wa * wa);
    b1 = b1 / wa;

    ad = 4.0 * a2 * fs * fs + 2.0 * a1 * fs + a0;
    bd = 4.0 * b2 * fs * fs + 2.0 * b1 * fs + b0;
    k = ad / bd;
    double S1_beta1 = (2.0 * b0 - 8.0 * b2 * fs * fs) / bd;
    double S1_beta2 = (4.0 * b2 * fs * fs - 2.0 * b1 * fs + b0) / bd;
    double S1_alpha1 = (2.0 * a0 - 8.0 * a2 * fs * fs) / ad;
    double S1_alpha2 = (4.0 * a2 * fs * fs - 2.0 * a1 * fs + a0) / ad;

    //==============================================
    // Calcul des coefficients numériques des filtres
    //==============================================
    coefficients[0] = (float32_t)k;
    coefficients[1] = (float32_t)S0_beta1;
    coefficients[2] = (float32_t)S0_beta2;
    coefficients[3] = (float32_t)S0_alpha1;
    coefficients[4] = (float32_t)S0_alpha2;
    coefficients[5] = (float32_t)S1_beta1;
    coefficients[6] = (float32_t)S1_beta2;
    coefficients[7] = (float32_t)S1_alpha1;
    coefficients[8] = (float32_t)S1_alpha2;
}
//=====================================================================
void IIR_init_f32( arm_iir_instance_f32 * S,  uint16_t numStages,  float32_t * pCoeffs,  float32_t * pState,  uint32_t blockSize)
{
	  S->numStages = numStages;
	  S->coef = pCoeffs;
	  S->pState = pState;
}
//=====================================================================
int IIR_filt_f32(arm_iir_instance_f32 *S, float* x, float* y)
{
    unsigned int i;
    float *wn_1_ptr,*wn_2_ptr,*coef_ptr;
    float output=0.0;
    float wn,wn_1,wn_2;

    coef_ptr = S->coef;                /* coefficient pointer */

    wn_1_ptr = S->pState;            /* first history */
    wn_2_ptr = wn_1_ptr + 1;           /* next history */

    output = *x * (*coef_ptr++);

    for (i = 0 ; i < S->numStages; i++)
        {
        wn_1 = *wn_1_ptr;           /* history values */
        wn_2 = *wn_2_ptr;

        output = output - wn_1 * (*coef_ptr++);
        wn = output - wn_2 * (*coef_ptr++);    /* poles */

        output = wn + wn_1 * (*coef_ptr++);
        output = output + wn_2 * (*coef_ptr++);      /* zeros */

        *wn_2_ptr++ = *wn_1_ptr;
        *wn_1_ptr++ = wn;
        wn_1_ptr++;
        wn_2_ptr++;
    }
    *y = output;
    return 0;
}
//=====================================================================




