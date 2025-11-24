#pragma once
#include <windows.h>
#include <stdio.h>
#include <math.h>
#include <mmsystem.h>
#include <stdlib.h>
#include "../Resource.h"
#include "../Analyzer/Analyzer.h"

#pragma comment(lib, "winmm.lib")

#define ID_OPEN_FILE   1001
#define ID_PLAY        1002
#define ID_STOP        1003
#define ID_EXIT        1004

extern HACCEL hAccel;
extern int windowWidth, windowHeight;

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void CreateMainMenu(HWND hwnd);
void DrawVisualizer(HDC hdc);