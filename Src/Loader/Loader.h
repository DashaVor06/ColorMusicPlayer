#pragma once
#include <windows.h>

BOOL LoadAudioFile(LPCWSTR filename);
void StartPlayback(void);
void StopPlayback(void);
void CleanupAudio(void);
