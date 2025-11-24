#pragma once
#include <windows.h>
#include "../Complex/ComplexNumbers.h"
#include <math.h>
#include <mmreg.h>
#include <mmsystem.h>
#include <stdio.h>

#pragma comment(lib, "winmm.lib")

#define BANDS 5
#define BAR_WIDTH 50
#define BAR_SPACING 20
#define MAX_HEIGHT 300
#define SAMPLE_RATE 44100
#define BUFFER_SIZE 4096
#define FFT_SIZE 2048

extern int barHeights[BANDS];
extern int targetHeights[BANDS];
extern float fftInput[FFT_SIZE];
extern float fftOutput[FFT_SIZE / 2];

extern HWAVEOUT hWaveOut;
extern WAVEHDR waveHeaders[2];
extern BYTE* audioData;
extern DWORD audioDataSize;
extern DWORD currentPosition;
extern DWORD sampleRate;
extern WORD bitsPerSample;
extern WORD channels;
extern BOOL isPlaying;

void ProcessAudioBuffer(BYTE* audioData, DWORD dataSize, DWORD sampleRate, WORD bitsPerSample, WORD channels);
void UpdateBars(void);
void CleanupAudio(void);
BOOL LoadAudioFile(LPCWSTR filename);

void StartPlayback(void);
void StopPlayback(void);
BOOL IsPlaying(void);