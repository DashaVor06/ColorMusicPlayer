#pragma once
#include <windows.h>

void CalculateBandHeights(float* fftData, int* targetHeights);
void ProcessAudioBuffer(BYTE* audioData, DWORD dataSize, DWORD sampleRate, WORD bitsPerSample, WORD channels);
void UpdateBars(void);
void SetMaxEnergyFromPeak(float rms, float peakAmplitude, float* maxEnergy);
void AnalyzeBufferLoudness(BYTE* audioData, DWORD dataSize, WORD bitsPerSample, WORD channels, float* rms, float* pickAmplitude, float* maxEnergy);