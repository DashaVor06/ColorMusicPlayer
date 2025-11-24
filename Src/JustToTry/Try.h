#pragma once
#include <windows.h>
#include <stdio.h>

#pragma pack(push, 1)
struct WAVHEADER
{
    char chunkId[4];
    unsigned long chunkSize;
    char format[4];
    char subchunk1Id[4];
    unsigned long subchunk1Size;
    unsigned short audioFormat;
    unsigned short numChannels;
    unsigned long sampleRate;
    unsigned long byteRate;
    unsigned short blockAlign;
    unsigned short bitsPerSample;
    char subchunk2Id[4];
    unsigned long subchunk2Size;
};
#pragma pack(pop)

void AnalyzeWavFile(void);

void DrawVisualizer(HDC hdc);