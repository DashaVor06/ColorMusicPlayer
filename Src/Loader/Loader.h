#pragma once
#include <windows.h>

void LoadFile(HWND hWnd, LPCWSTR filename);
BOOL LoadDataFromFile(LPCWSTR filename);
void StartPlayback(void);
void StopPlayback(void);
void CleanupAudio(void);
