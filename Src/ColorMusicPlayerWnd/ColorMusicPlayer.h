#pragma once
#include <windows.h>

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
HWND CreateStatusBar(HWND hwnd, HFONT hFont);
void ChangeStatusBarValues(WORD channels, DWORD sampleRate, WORD bitsPerSample, float pickAmplitude, float rms);
void CreateMainMenu(HWND hwnd, HFONT hFont);
void DrawVisualizer(HDC hdc);

void CreateMyFont(int size);
void SetSystemFonts(HFONT hFont);