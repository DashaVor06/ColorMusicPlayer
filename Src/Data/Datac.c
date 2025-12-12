#include "Data.h"
#include <math.h>

int BANDS = 10;
int BAR_SPACING = 5;
int HIDE = 0;
int CENTER = 0;
int BAR_WIDTH = 50;
int maxBarHeight = 300;

int* barHeightsLeft = NULL;
int* barHeightsRight = NULL;
int* targetHeightsLeft = NULL;
int* targetHeightsRight = NULL;
int* bandBounds = NULL;
int* bandBoundsHz = NULL;

float fftInput[FFT_SIZE];
float fftOutput[FFT_SIZE / 2];

HWAVEOUT hWaveOut = NULL;
WAVEHDR waveHeaders[2];
BYTE* audioData = NULL;
DWORD audioDataSize = 0;
DWORD currentPosition = 0;
DWORD tempPosition = 0;
DWORD sampleRate = 44100;
WORD bitsPerSample = 16;
WORD channels = 2;

HACCEL hAccel = NULL;
int windowWidth = 1060, windowHeight = 860;
int settingsWindowWidth = 260, settingsWindowHeight = 280;
HWND hStatusBar;

HWND hEditBars, hEditSpacing, hSpinBars, hSpinSpacing;
HFONT hFont, hCheckHideLabels, hCheckFromCenter;;

BOOL isPlaying = FALSE;
BOOL isForcedClose = FALSE;
float maxEnergy = 0;
float rms = 0;
float pickAmplitude = 0;

WCHAR strFileName[MAX_PATH] = { 0 };

HKEY hCurrUser = HKEY_CURRENT_USER;
const wchar_t* path = L"SOFTWARE\\ColorMusicPlayer";

//params
const wchar_t* paramBands = L"Bars";
const wchar_t* paramSpacing = L"Spacing";
const wchar_t* paramWidth = L"Width";
const wchar_t* paramHeight = L"Height";
const wchar_t* paramHide = L"Hide";
const wchar_t* paramCenter = L"Center";

void InitializeArrays(int size) {
    free(barHeightsLeft);
    free(barHeightsRight);
    free(targetHeightsLeft);
    free(targetHeightsRight);
    free(bandBounds);

    barHeightsLeft = (int*)malloc(size * sizeof(int));
    barHeightsRight = (int*)malloc(size * sizeof(int));
    targetHeightsLeft = (int*)malloc(size * sizeof(int));
    targetHeightsRight = (int*)malloc(size * sizeof(int));
    bandBounds = (int*)calloc(BANDS + 1, sizeof(int));
    if (bandBounds == NULL) return;

    bandBounds[0] = 0;
    int totalBins = FFT_SIZE / 2;
    for (int i = 1; i <= BANDS; i++) {
        double ratio = (double)i / BANDS;
        bandBounds[i] = (int)(pow(10.0, log10(totalBins) * ratio));

        if (bandBounds[i] <= bandBounds[i - 1]) {
            bandBounds[i] = bandBounds[i - 1] + 1;
        }
    }
    bandBounds[BANDS] = totalBins;

    bandBoundsHz = (int*)calloc(BANDS + 1, sizeof(int));
    if (bandBoundsHz == NULL) return;
    for (int i = 0; i <= BANDS; i++) {
        bandBoundsHz[i] = (int)(bandBounds[i] * sampleRate / FFT_SIZE);
    }
}

void DeleteObjects() {

    free(barHeightsLeft);
    free(barHeightsRight);
    free(targetHeightsLeft);
    free(targetHeightsRight);
    free(bandBounds);

    DeleteObject(hFont);

}