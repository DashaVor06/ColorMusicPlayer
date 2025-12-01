#pragma once
#include <windows.h>

void CalculateBandHeights(float* fftData, int* targetHeights);
void ProcessAudioBuffer(BYTE* audioData, DWORD dataSize, DWORD sampleRate, WORD bitsPerSample, WORD channels);
void UpdateBars(void);
void CALLBACK WaveOutProc(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2);
void AnalyzeBufferLoudness(BYTE* audioData, DWORD dataSize, WORD bitsPerSample, WORD channels);