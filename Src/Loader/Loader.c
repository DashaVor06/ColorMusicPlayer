#include "Loader.h"

#include "../Data/Data.h"
#include "../Analyzer/Analyzer.h"
#include "../ColorMusicPlayerWnd/ColorMusicPlayer.h"
#include <stdio.h>
#include <math.h>

float FindMaxAmplitudeInAudioData(void) {
    if (!audioData || audioDataSize == 0) {
        return 0.0f;
    }

    float maxAmplitude = 0.0f;
    int samples = audioDataSize / (bitsPerSample / 8) / channels;
    short* sampleData = (short*)audioData;

    for (int i = 0; i < samples; i++) {
        float amplitude = 0.0f;

        if (channels == 2) {
            short left = sampleData[i * 2];
            short right = sampleData[i * 2 + 1];
            amplitude = max(fabs((float)left), fabs((float)right)) / 32768.0f;
        }
        else {
            amplitude = fabs((float)sampleData[i]) / 32768.0f;
        }

        if (amplitude > maxAmplitude) {
            maxAmplitude = amplitude;
        }
    }

    return maxAmplitude;
}

void LoadFile(HWND hWnd, LPCWSTR filename) {
    if (LoadDataFromFile(filename)) {
        WCHAR title[MAX_PATH + 50];

        WCHAR* fileNameOnly = wcsrchr(filename, L'\\');
        if (!fileNameOnly) fileNameOnly = wcsrchr(filename, L'/');
        if (fileNameOnly) fileNameOnly++;
        else fileNameOnly = filename;

        wsprintf(title, L"Цветомузыкальный плеер - %s", fileNameOnly);

        SetWindowTextW(hWnd, title);
        StartPlayback();
    }
    else {
        MessageBoxW(hWnd, L"Не удалось загрузить WAV файл",
            L"Ошибка", MB_OK | MB_ICONERROR);
    }
}

BOOL LoadDataFromFile(LPCWSTR filename) {
    CleanupAudio();

    FILE* file = _wfopen(filename, L"rb");
    if (!file) {
        MessageBox(NULL, L"Не удалось открыть файл", L"Ошибка", MB_ICONERROR);
        return FALSE;
    }

    char riffHeader[12];
    if (fread(riffHeader, 1, 12, file) != 12) {
        fclose(file);
        return FALSE;
    }

    if (*(DWORD*)(riffHeader + 0) != 0x46464952 ||
        *(DWORD*)(riffHeader + 8) != 0x45564157) {
        fclose(file);
        MessageBox(NULL, L"Неверный формат WAV файла", L"Ошибка", MB_ICONERROR);
        return FALSE;
    }

    BOOL foundFormat = FALSE;
    BOOL foundData = FALSE;
    WAVEFORMATEX wfx = { 0 };

    while (!foundData) {
        char chunkHeader[8];
        if (fread(chunkHeader, 1, 8, file) != 8) break;

        DWORD chunkSize = *(DWORD*)(chunkHeader + 4);

        if (*(DWORD*)(chunkHeader + 0) == 0x20746D66) { // "fmt "
            if (chunkSize >= 16) {
                fread(&wfx, 1, 16, file);
                channels = wfx.nChannels;
                sampleRate = wfx.nSamplesPerSec;
                bitsPerSample = wfx.wBitsPerSample;
                foundFormat = TRUE;
            }
            fseek(file, chunkSize - 16, SEEK_CUR);
        }
        else if (*(DWORD*)(chunkHeader + 0) == 0x61746164) { // "data"
            audioDataSize = chunkSize;
            audioData = (BYTE*)malloc(audioDataSize);
            if (!audioData) {
                fclose(file);
                return FALSE;
            }
            if (fread(audioData, 1, audioDataSize, file) != audioDataSize) {
                free(audioData);
                audioData = NULL;
                fclose(file);
                return FALSE;
            }
            foundData = TRUE;
        }
        else {
            fseek(file, chunkSize, SEEK_CUR);
        }
    }

    fclose(file);

    if (!foundData || !foundFormat) {
        if (audioData) free(audioData);
        audioData = NULL;
        MessageBox(NULL, L"Не удалось найти аудиоданные в файле", L"Ошибка", MB_ICONERROR);
        return FALSE;
    }

    AnalyzeBufferLoudness(audioData, audioDataSize, bitsPerSample, channels);
    ChangeStatusBarValues(channels, sampleRate, bitsPerSample, pickAmplitude, rms);

    return TRUE;
}

void StartPlayback(void) {
    if (isPlaying){
        return;
    }

    isForcedClose = FALSE;

    if (!audioData) {
        MessageBox(NULL, L"Аудиофайл не загружен", L"Ошибка", MB_ICONERROR);
        return;
    }

    WAVEFORMATEX wfx;
    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = channels;
    wfx.nSamplesPerSec = sampleRate;
    wfx.wBitsPerSample = bitsPerSample;
    wfx.nBlockAlign = channels * (bitsPerSample / 8);
    wfx.nAvgBytesPerSec = sampleRate * wfx.nBlockAlign;
    wfx.cbSize = 0;

    MMRESULT result = waveOutOpen(&hWaveOut, WAVE_MAPPER, &wfx,
        (DWORD_PTR)WaveOutProc, 0, CALLBACK_FUNCTION);

    if (result != MMSYSERR_NOERROR) {
        MessageBox(NULL, L"Не удалось открыть аудиоустройство", L"Ошибка", MB_ICONERROR);
        return;
    }

    currentPosition = 0;
    isPlaying = TRUE;

    ZeroMemory(waveHeaders, sizeof(waveHeaders));

    for (int i = 0; i < 2; i++) {
        if (currentPosition >= audioDataSize) {
            break;
        }

        DWORD bytesLeft = audioDataSize - currentPosition;
        DWORD chunkSize = min(bytesLeft, BUFFER_SIZE * sizeof(short) * channels);

        waveHeaders[i].lpData = (LPSTR)(audioData + currentPosition);
        waveHeaders[i].dwBufferLength = chunkSize;
        waveHeaders[i].dwFlags = 0;

        result = waveOutPrepareHeader(hWaveOut, &waveHeaders[i], sizeof(WAVEHDR));
        if (result != MMSYSERR_NOERROR) {
            for (int j = 0; j < i; j++) {
                waveOutUnprepareHeader(hWaveOut, &waveHeaders[j], sizeof(WAVEHDR));
            }
            waveOutClose(hWaveOut);
            hWaveOut = NULL;
            isPlaying = FALSE;
            MessageBox(NULL, L"Ошибка подготовки аудиобуфера", L"Ошибка", MB_ICONERROR);
            return;
        }

        result = waveOutWrite(hWaveOut, &waveHeaders[i], sizeof(WAVEHDR));
        if (result != MMSYSERR_NOERROR) {
            for (int j = 0; j <= i; j++) {
                waveOutUnprepareHeader(hWaveOut, &waveHeaders[j], sizeof(WAVEHDR));
            }
            waveOutClose(hWaveOut);
            hWaveOut = NULL;
            isPlaying = FALSE;
            MessageBox(NULL, L"Ошибка отправки аудиоданных", L"Ошибка", MB_ICONERROR);
            return;
        }

        currentPosition += chunkSize;
    }
}

void StopPlayback(void) {
    isPlaying = FALSE;

    for (int i = 0; i < BANDS; i++) {
        targetHeightsLeft[i] = 0;
        targetHeightsRight[i] = 0;
    }
    UpdateBars();

    HWND hwnd = GetActiveWindow();
    InvalidateRect(hwnd, NULL, TRUE);
    UpdateWindow(hwnd);

    currentPosition = 0;
}

void CleanupAudio(void) {
    isForcedClose = TRUE;
    isPlaying = FALSE;

    if (hWaveOut) {
        waveOutReset(hWaveOut);

        MMRESULT result = waveOutClose(hWaveOut);
        hWaveOut = NULL;
    }

    if (audioData) {
        free(audioData);
        audioData = NULL;
    }
    audioDataSize = 0;
    currentPosition = 0;
}