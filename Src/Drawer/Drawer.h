#pragma once
#include <Windows.h>

#include "../Data/Data.h"

void FormatFrequencyRange(char* buffer, size_t bufferSize, int freq1Hz, int freq2Hz);
void DrawSingleVisualizer(HDC hdc, int x, int y, int width, int height, const char* label, int channel);
void DrawVisualizer(HDC hdc);
int GetBarHeightForChannel(int band, int channel);
void CreateMyFont(int size);
RGB Hsv_to_rgb(float h, float s, float v);
RGB GetBarColor(int bandIndex, int bandCount, float energy, float maxEnergy);