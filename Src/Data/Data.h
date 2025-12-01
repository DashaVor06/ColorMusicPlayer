#pragma once
#include <windows.h>

#define ID_OPEN_FILE   1001
#define ID_PLAY        1002
#define ID_STOP        1003
#define ID_EXIT        1004

#define BUFFER_SIZE 4096
#define FFT_SIZE 2048

extern int BANDS;
extern int BAR_WIDTH;
extern int BAR_SPACING;
extern int MAX_HEIGHT;

extern int* barHeightsLeft;
extern int* barHeightsRight;
extern int* targetHeightsLeft;
extern int* targetHeightsRight;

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

extern HACCEL hAccel;
extern HWND hStatusBar;
extern int windowWidth, windowHeight;

extern BOOL isPlaying;
extern BOOL isForcedClose;
extern float maxEnergy;
extern float rms;
extern float pickAmplitude;

typedef struct {
    float real;
    float imag;
} ComplexFloat;

typedef struct {
    BYTE* audioData;
    DWORD dataSize;
    DWORD sampleRate;
    WORD bitsPerSample;
    WORD channels;
} AudioProcessData;

void InitializeArrays(int size);