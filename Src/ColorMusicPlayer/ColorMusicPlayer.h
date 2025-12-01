#pragma once
#include <windows.h>

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
HWND CreateStatusBar(HWND hwnd);
void ChangeStatusBarValues(WORD channels, DWORD sampleRate, WORD bitsPerSample, float pickAmplitude, float rms);
void CreateMainMenu(HWND hwnd);
void DrawVisualizer(HDC hdc);
