#include "Data.h"

int BANDS = 5;
int BAR_WIDTH = 50;
int BAR_SPACING = 20;
int MAX_HEIGHT = 300;

int* barHeightsLeft = NULL;
int* barHeightsRight = NULL;
int* targetHeightsLeft = NULL;
int* targetHeightsRight = NULL;

float fftInput[FFT_SIZE];
float fftOutput[FFT_SIZE / 2];

HWAVEOUT hWaveOut = NULL;
WAVEHDR waveHeaders[2];
BYTE* audioData = NULL;
DWORD audioDataSize = 0;
DWORD currentPosition = 0;
DWORD sampleRate = 44100;
WORD bitsPerSample = 16;
WORD channels = 2;

HACCEL hAccel = NULL;
int windowWidth = 660, windowHeight = 860;
HWND hStatusBar;

BOOL isPlaying = FALSE;
BOOL isForcedClose = FALSE;
float maxEnergy = 0;
float rms = 0;
float pickAmplitude = 0;

void InitializeArrays(int size) {
    barHeightsLeft = (int*)malloc(size * sizeof(int));
    barHeightsRight = (int*)malloc(size * sizeof(int));
    targetHeightsLeft = (int*)malloc(size * sizeof(int));
    targetHeightsRight = (int*)malloc(size * sizeof(int));
}