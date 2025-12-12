#pragma once
#include <windows.h>

void LoadFile(HWND hWnd, LPCWSTR filename);
BOOL LoadDataFromFile(LPCWSTR filename);
void StartPlayback();
void ContinuePlayback();
void StopPlayback();
void CleanupAudio();
void CALLBACK WaveOutProc(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2);
DWORD WINAPI ProcessAudioThread(LPVOID param);
