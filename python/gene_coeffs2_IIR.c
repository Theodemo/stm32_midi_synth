#include <stdio.h>

// Fonction pour calculer la convolution entre deux tableaux
void convolution(const int *f, int nf, const int *g, int ng, int *result) {
    // Taille du tableau résultat
    int nr = nf + ng - 1;
    
    // Initialisation du tableau résultat à 0
    for (int i = 0; i < nr; i++) {
        result[i] = 0;
    }
    
    // Calcul de la convolution
    for (int n = 0; n < nr; n++) {
        for (int m = 0; m < nf; m++) {
            if (n - m >= 0 && n - m < ng) {
                result[n] += f[m] * g[n - m];
            }
        }
    }
}


float32_t *coefficients = S->pCoeffs;
float32_t cutoff_freq = 0.0;

// Calcul de la fréquence de coupure en fonction du type de filtre
if (filter_type == 0) {
    cutoff_freq = fc1;
} else if (filter_type == 1) {
    cutoff_freq = fc2;
}

double fc = fc2;
double fs = fe;
double Ts = 1/fs;
int Q = 1;



double S0_a0 = 1.0;
double S0_a1 = 0;
double S0_a2 = 0;
double S0_b0 = 1.0;
double S0_b1 = 0.765367/Q;
double S0_b2 = 1.0;

double S1_a0 = 1.0;
double S1_a1 = 0;
double S1_a2 = 0;
double S1_b0 = 1.0;
double S1_b1 = 1.847759/Q;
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
double wa = 2.0*fs*tan(PI*cutoff_freq/fs);
a2 = a2/(wa*wa);
a1 = a1/wa;

// prewarp(b0, b1, b2)
b2 = b2/(wa*wa);
b1 = b1/wa;



double ad = 4.0*a2*fs*fs + 2.0*a1*fs + a0;
double bd = 4.0*b2*fs*fs + 2.0*b1*fs + b0;
double k = ad/bd;
double S0_beta1 = (2.0*b0 - 8.0*b2*fs*fs)/bd;
double S0_beta2 = (4.0*b2 * fs*fs - 2.0*b1*fs + b0)/bd;
double S0_alpha1 = (2.0*a0 - 8.0*a2*fs*fs)/ad;
double S0_alpha2 = (4.0*a2*fs*fs - 2.0*a1*fs + a0)/ad;
double S0_k = k;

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
wa = 2.0*fs*tan(PI*fc/fs);
a2 = a2/(wa*wa);
a1 = a1/wa;

// prewarp(b0, b1, b2, fc, fs)
b2 = b2/(wa*wa);
b1 = b1/wa;


ad = 4.0*a2*fs*fs + 2.0*a1*fs + a0;
bd = 4.0*b2*fs*fs + 2.0*b1*fs + b0;
k = ad/bd;
double S1_beta1 = (2.0*b0 - 8.0*b2*fs*fs)/bd;
double S1_beta2 = (4.0*b2 * fs*fs - 2.0*b1*fs + b0)/bd;
double S1_alpha1 = (2.0*a0 - 8.0*a2*fs*fs)/ad;
double S1_alpha2 = (4.0*a2*fs*fs - 2.0*a1*fs + a0)/ad;
double S1_k = k;

//==============================================
// Calcul des coefficients numériques des filtres
//==============================================

double num0[3] = {1, S0_alpha1, S0_alpha2};
double den0[3] = {1, S0_beta1, S0_beta2};

double num1[3] = {1, S1_alpha1, S1_alpha2};
double den1[3] = {1, S1_beta1, S1_beta2};

double num[5], den[5];


int i, j;
for (i = 0; i < 5; i++) {
    num[i] = 0;
    den[i] = 0;
}

for (i = 0; i < 3; i++) {
    for (j = 0; j < 3; j++) {
        num[i+j] += num0[i] * num1[j];
        den[i+j] += den0[i] * den1[j];
    }
}





int main() {
    // Exemple d'utilisation
    int f[] = {1, 2, 3};
    int nf = sizeof(f) / sizeof(f[0]);
    
    int g[] = {4, 5};
    int ng = sizeof(g) / sizeof(g[0]);
    
    int result[nf + ng - 1];
    
    convolution(f, nf, g, ng, result);
    
    // Affichage du résultat
    printf("Résultat de la convolution : ");
    for (int i = 0; i < nf + ng - 1; i++) {
        printf("%d ", result[i]);
    }
    printf("\n");
    
    return 0;
}
