#pragma once
#include <windows.h>

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void CreateMainMenu(HWND hwnd, HFONT hFont);
HWND CreateStatusBar(HWND hwnd, HFONT hFont);
void UpdateStatusBarParts(HWND hwndStatus);
void ChangeStatusBarValues(WORD channels, DWORD sampleRate, WORD bitsPerSample, float pickAmplitude, float rms);
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
