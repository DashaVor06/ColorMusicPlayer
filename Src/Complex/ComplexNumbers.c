#include "ComplexNumbers.h"

#include "../Data/Data.h"
#include <math.h>

ComplexFloat complex_create(float real, float imag) {
    ComplexFloat result = { real, imag };
    return result;
}

ComplexFloat complex_add(ComplexFloat a, ComplexFloat b) {
    return complex_create(a.real + b.real, a.imag + b.imag);
}

ComplexFloat complex_sub(ComplexFloat a, ComplexFloat b) {
    return complex_create(a.real - b.real, a.imag - b.imag);
}

ComplexFloat complex_mul(ComplexFloat a, ComplexFloat b) {
    return complex_create(
        a.real * b.real - a.imag * b.imag,
        a.real * b.imag + a.imag * b.real
    );
}

ComplexFloat complex_exp(float angle) {
    return complex_create(cosf(angle), sinf(angle));
}

void FFT(ComplexFloat* x, int n) {
    int i, j, len;
    ComplexFloat wlen, w, u, v, temp;
    float angle;

    for (i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j >= bit; bit >>= 1) j -= bit;
        j += bit;
        if (i < j) {
            temp = x[i];
            x[i] = x[j];
            x[j] = temp;
        }
    }

    for (len = 2; len <= n; len <<= 1) {
        angle = -2.0f * 3.14159265358979323846f / len;
        wlen = complex_exp(angle);

        for (i = 0; i < n; i += len) {
            w = complex_create(1.0f, 0.0f);
            for (j = 0; j < len / 2; j++) {
                u = x[i + j];
                v = complex_mul(x[i + j + len / 2], w);
                x[i + j] = complex_add(u, v);
                x[i + j + len / 2] = complex_sub(u, v);
                w = complex_mul(w, wlen);
            }
        }
    }
}

void ComputeAmplitudes(ComplexFloat* complexData, float* amplitudes, int n) {
    for (int i = 0; i < n; i++) {
        amplitudes[i] = sqrtf(complexData[i].real * complexData[i].real +
            complexData[i].imag * complexData[i].imag);
    }
}

void RealFFT(float* input, float* output, int n) {
    ComplexFloat* complexData = (ComplexFloat*)malloc(n * sizeof(ComplexFloat));
    if (complexData == NULL) return;

    for (int i = 0; i < n; i++) {
        complexData[i] = complex_create(input[i], 0.0f);
    }

    FFT(complexData, n);
    ComputeAmplitudes(complexData, output, n / 2);
    free(complexData);
}