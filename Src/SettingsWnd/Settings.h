#pragma once
#include <windows.h>

void WinSettings(HWND parent);
LRESULT CALLBACK SettingsProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
void CreateControls(HWND hwnd);