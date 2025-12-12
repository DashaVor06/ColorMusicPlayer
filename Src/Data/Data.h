#pragma once
#include <windows.h>

#define ID_OPEN_FILE   1001
#define ID_PLAY        1002
#define ID_CONTINUE    1003
#define ID_STOP        1004
#define ID_EXIT        1005
#define ID_SETTINGS    1006
#define ID_OPEN_FILE_FROM_CMD 1007
#define WM_UPDATE_STATUS_BAR 1008

#define IDC_SPIN_BARS  1009
#define IDC_SPIN_SPACING 1010
#define IDC_BUTTON_OK  1011
#define IDC_EDIT_BARS  1012
#define IDC_EDIT_SPACING 1013
#define IDC_STATIC_SPACING 1014
#define IDC_STATIC_BARS 1015
#define IDC_CHECK_HIDE_LABELS 1016
#define IDC_CHECK_FROM_CENTER 1017

#define BUFFER_SIZE 4096
#define FFT_SIZE 2048

#define MIN_BANDS 5
#define MAX_BANDS 100
#define MIN_SPACING 0
#define MAX_SPACING 20

#define MIN_WIDTH 660
#define MIN_HEIGHT 860

#define WIDTH_OFFSET 20

extern int BANDS;
extern int BAR_WIDTH;
extern int BAR_SPACING;
extern int maxBarHeight;
extern int HIDE, CENTER;

extern int* barHeightsLeft;
extern int* barHeightsRight;
extern int* targetHeightsLeft;
extern int* targetHeightsRight;
extern int* bandBounds;
extern int* bandBoundsHz;

extern float fftInput[FFT_SIZE];
extern float fftOutput[FFT_SIZE / 2];

extern HWAVEOUT hWaveOut;
extern WAVEHDR waveHeaders[2];
extern BYTE* audioData;
extern DWORD audioDataSize;
extern DWORD currentPosition;
extern DWORD tempPosition;
extern DWORD sampleRate;
extern WORD bitsPerSample;
extern WORD channels;
extern float maxEnergy;
extern float rms;
extern float pickAmplitude;

extern HACCEL hAccel;
extern HWND hStatusBar;
extern int windowWidth, windowHeight;
extern int settingsWindowWidth, settingsWindowHeight;

extern HWND hEditBars, hEditSpacing, hSpinBars, hSpinSpacing;
extern HFONT hFont, hCheckHideLabels, hCheckFromCenter;

extern BOOL isPlaying;
extern BOOL isForcedClose;


extern WCHAR strFileName[MAX_PATH];

extern HKEY hCurrUser;
extern const wchar_t* path;

//params
extern const wchar_t* paramBands, *paramSpacing;
extern const wchar_t* paramWidth, *paramHeight;
extern const wchar_t* paramHide, *paramCenter;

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

typedef struct { 
    unsigned char r, g, b; 
} RGB;

void InitializeArrays(int size);