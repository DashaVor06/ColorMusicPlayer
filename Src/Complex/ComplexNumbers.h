#pragma once
#include <Windows.h>
#include <math.h>

typedef struct {
    float real;
    float imag;
} ComplexFloat;

ComplexFloat complex_create(float real, float imag);
ComplexFloat complex_add(ComplexFloat a, ComplexFloat b);
ComplexFloat complex_sub(ComplexFloat a, ComplexFloat b);
ComplexFloat complex_mul(ComplexFloat a, ComplexFloat b);
ComplexFloat complex_exp(float angle);

void RealFFT(float* input, float* output, int n);
void ComputeAmplitudes(ComplexFloat* complexData, float* amplitudes, int n);
void FFT(ComplexFloat* x, int n);