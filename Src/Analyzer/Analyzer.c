#include "Analyzer.h"

#include "../Data/Data.h"
#include "../Complex/ComplexNumbers.h"
#include "../ColorMusicPlayer/ColorMusicPlayer.h"
#include "../Loader/Loader.h"

#include <math.h>
#include <mmreg.h>
#include <mmsystem.h>
#include <stdio.h>
#include <stdlib.h>

#pragma comment(lib, "winmm.lib")

void UpdateBars(void) {
    for (int i = 0; i < BANDS; i++) {
        barHeightsLeft[i] = targetHeightsLeft[i];
        if (barHeightsLeft[i] < 0) barHeightsLeft[i] = 0;
        else if (barHeightsLeft[i] > MAX_HEIGHT) barHeightsLeft[i] = MAX_HEIGHT;

        barHeightsRight[i] = targetHeightsRight[i];
        if (barHeightsRight[i] < 0) barHeightsRight[i] = 0;
        else if (barHeightsRight[i] > MAX_HEIGHT) barHeightsRight[i] = MAX_HEIGHT;
    }
}

void CalculateBandHeights(float* fftData, int* targetHeights) {
    float *bandEnergy = (float*)calloc(BANDS, sizeof(float));
    int *bandCounts = (int*)calloc(BANDS, sizeof(int));

    int *bandBounds = (int*)calloc(BANDS + 1, sizeof(int));
    if (bandBounds == NULL) {
        return;
    }
    bandBounds[0] = 0;
    bandBounds[1] = 10;
    bandBounds[2] = 50;
    bandBounds[3] = 200;
    bandBounds[4] = 800;
    bandBounds[5] = FFT_SIZE / 2;

    for (int i = 0; i < FFT_SIZE / 2; i++) {
        for (int band = 0; band < BANDS; band++) {
            if (i >= bandBounds[band] && i < bandBounds[band + 1]) {
                bandEnergy[band] += fftData[i];
                bandCounts[band]++;
                break;
            }
        }
    }

    for (int i = 0; i < BANDS; i++) {
        if (bandCounts[i] > 0) {
            float energy = bandEnergy[i] / bandCounts[i];

            if (energy > maxEnergy) {
                energy = maxEnergy;
            }
            float ratio = energy / maxEnergy;

            targetHeights[i] = (int)(ratio * MAX_HEIGHT);

            if (targetHeights[i] < 0) targetHeights[i] = 0;
            if (targetHeights[i] > MAX_HEIGHT) targetHeights[i] = MAX_HEIGHT;
        }
        else {
            targetHeights[i] = 0;
        }
    }

    free(bandBounds);
    free(bandCounts);
    free(bandEnergy);
}

float ReadSample(BYTE* audioData, int sampleIndex, WORD bitsPerSample, WORD channels) {
    int bytesPerSample = bitsPerSample / 8;
    int byteOffset = sampleIndex * bytesPerSample * channels;

    switch (bitsPerSample) {
    case 8: {
        BYTE sample = audioData[byteOffset];
        return (sample - 128) / 128.0f;
    }
    case 16: {
        short sample = *((short*)(audioData + byteOffset));
        return sample / 32768.0f;
    }
    case 24: {
        BYTE* ptr = audioData + byteOffset;
        int sample = (ptr[2] << 16) | (ptr[1] << 8) | ptr[0];
        if (sample & 0x800000) sample |= 0xFF000000;
        return sample / 8388608.0f;
    }
    case 32: {
        int sample = *((int*)(audioData + byteOffset));
        return sample / 2147483648.0f;
    }
    default:
        return 0.0f;
    }
}

void SetMaxEnergyFromPeak(float rms, float peakAmplitude) {
    float amplitude = (rms + peakAmplitude) / 2;
    float coefficient;
    if (amplitude < 0.3f) coefficient = 60.0f;
    else if (amplitude < 0.6f) coefficient = 100.0f;
    else if (amplitude < 0.8f) coefficient = 130.0f;
    else coefficient = 160.0f;

    maxEnergy = amplitude * coefficient;
}

void AnalyzeBufferLoudness(BYTE* audioData, DWORD dataSize, WORD bitsPerSample, WORD channels) {
    if (!audioData || dataSize == 0) return;

    int bytesPerSample = bitsPerSample / 8;
    int totalSamples = dataSize / bytesPerSample / channels;

    pickAmplitude = 0.0f;
    double sumSquares = 0.0;
    int validSamples = 0;

    for (int i = 0; i < totalSamples; i++) {
        float sampleValue = ReadSample(audioData, i, bitsPerSample, channels);
        float absValue = fabsf(sampleValue);

        if (absValue > pickAmplitude) {
            pickAmplitude = absValue;
        }

        if (absValue > 0.001f) {
            sumSquares += (double)(sampleValue * sampleValue);
            validSamples++;
        }
    }

    rms = 0.0f;
    if (validSamples > 0) {
        rms = (float)sqrt(sumSquares / validSamples);
    }

    if (rms > 0.0f) {
        SetMaxEnergyFromPeak(rms, pickAmplitude);
    }
}

void ProcessAudioBuffer(BYTE* audioData, DWORD dataSize, DWORD sampleRate, WORD bitsPerSample, WORD channels) {
    int bytesPerSample = bitsPerSample / 8;
    int samples = dataSize / bytesPerSample / channels;

    static float fftInputLeft[FFT_SIZE];
    static float fftInputRight[FFT_SIZE];
    static float fftOutputLeft[FFT_SIZE / 2];
    static float fftOutputRight[FFT_SIZE / 2];

    if (channels == 2) {
        for (int j = 0; j < samples / 2 && j < FFT_SIZE; j++) {
            fftInputLeft[j] = ReadSample(audioData, j * 2, bitsPerSample, channels);
            fftInputRight[j] = ReadSample(audioData, j * 2 + 1, bitsPerSample, channels);
        }

        for (int j = samples / 2; j < FFT_SIZE; j++) {
            fftInputLeft[j] = 0.0f;
            fftInputRight[j] = 0.0f;
        }

        RealFFT(fftInputLeft, fftOutputLeft, FFT_SIZE);
        RealFFT(fftInputRight, fftOutputRight, FFT_SIZE);

        CalculateBandHeights(fftOutputLeft, targetHeightsLeft);
        CalculateBandHeights(fftOutputRight, targetHeightsRight);
    }
    else {
        for (int j = 0; j < samples && j < FFT_SIZE; j++) {
            fftInputLeft[j] = ReadSample(audioData, j, bitsPerSample, channels);
        }

        for (int j = samples; j < FFT_SIZE; j++) {
            fftInputLeft[j] = 0.0f;
        }

        RealFFT(fftInputLeft, fftOutputLeft, FFT_SIZE);

        CalculateBandHeights(fftOutputLeft, targetHeightsLeft);
        CalculateBandHeights(fftOutputLeft, targetHeightsRight);
    }

    UpdateBars();
}

DWORD WINAPI ProcessAudioThread(LPVOID param) {
    AudioProcessData* data = (AudioProcessData*)param;

    ProcessAudioBuffer(data->audioData, data->dataSize, data->sampleRate, data->bitsPerSample, data->channels);

    free(data->audioData);
    free(data);
    return 0;
}

void CALLBACK WaveOutProc(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2) {
    if (isForcedClose) return;

    if (uMsg == WOM_DONE) {
        WAVEHDR* hdr = (WAVEHDR*)dwParam1;

        waveOutUnprepareHeader(hwo, hdr, sizeof(WAVEHDR));

        if (!isPlaying) {
            return;
        }

        if (currentPosition >= audioDataSize) {
            isPlaying = FALSE;
            return;
        }

        if (hdr->dwBufferLength > 0) {
            DWORD dataSize = hdr->dwBufferLength;
            BYTE* audioCopy = (BYTE*)malloc(dataSize);
            AudioProcessData* processData = (AudioProcessData*)malloc(sizeof(AudioProcessData));

            if (audioCopy && processData) {
                memcpy(audioCopy, hdr->lpData, dataSize);

                processData->audioData = audioCopy;
                processData->dataSize = dataSize;
                processData->sampleRate = sampleRate;
                processData->bitsPerSample = bitsPerSample;
                processData->channels = channels;

                HANDLE thread = CreateThread(NULL, 0, ProcessAudioThread, processData, 0, NULL);
                if (thread) {
                    CloseHandle(thread);
                }
            }
            else {
                if (audioCopy) free(audioCopy);
                if (processData) free(processData);
            }
        }

        DWORD bytesLeft = audioDataSize - currentPosition;
        DWORD chunkSize = min(bytesLeft, BUFFER_SIZE * sizeof(short) * channels);

        hdr->lpData = (LPSTR)(audioData + currentPosition);
        hdr->dwBufferLength = chunkSize;
        hdr->dwFlags = 0;

        if (waveOutPrepareHeader(hwo, hdr, sizeof(WAVEHDR)) == MMSYSERR_NOERROR) {
            if (waveOutWrite(hwo, hdr, sizeof(WAVEHDR)) == MMSYSERR_NOERROR) {
                currentPosition += chunkSize;
            }
            else {
                isPlaying = FALSE;
            }
        }
        else {
            isPlaying = FALSE;
        }
    }
}




/*
void GroupIntoBands(void) {
    float bandEnergy[BANDS] = { 0 };
    int bandCounts[BANDS] = { 0 };

    int bandBounds[BANDS + 1] = { 0, 10, 50, 200, 800, FFT_SIZE / 2 };

    for (int i = 0; i < FFT_SIZE / 2; i++) {
        for (int band = 0; band < BANDS; band++) {
            if (i >= bandBounds[band] && i < bandBounds[band + 1]) {
                bandEnergy[band] += fftOutput[i];
                bandCounts[band]++;
                break;
            }
        }
    }

    for (int i = 0; i < BANDS; i++) {
        if (bandCounts[i] > 0) {
            float energy = bandEnergy[i] / bandCounts[i];
            float logEnergy = log10f(energy * 1000.0f + 1.0f);
            targetHeights[i] = (int)(logEnergy * MAX_HEIGHT / 3.0f);

            if (targetHeights[i] < 0) targetHeights[i] = 0;
            if (targetHeights[i] > MAX_HEIGHT) targetHeights[i] = MAX_HEIGHT;
        }
    }
}*/
/*
void GroupIntoBands(void) {
    float bandEnergy[BANDS] = { 0 };
    int bandCounts[BANDS] = { 0 };

    int bandBounds[BANDS + 1] = { 0, 10, 50, 200, 800, FFT_SIZE / 2 };

    const float MAX_ENERGY = 150.0f;

    // Суммируем энергию по полосам
    for (int i = 0; i < FFT_SIZE / 2; i++) {
        for (int band = 0; band < BANDS; band++) {
            if (i >= bandBounds[band] && i < bandBounds[band + 1]) {
                bandEnergy[band] += fftOutput[i];
                bandCounts[band]++;
                break;
            }
        }
    }

    // Рассчитываем высоты столбцов
    for (int i = 0; i < BANDS; i++) {
        if (bandCounts[i] > 0) {
            float energy = bandEnergy[i] / bandCounts[i];

            // Ограничиваем энергию сверху
            if (energy > MAX_ENERGY) {
                char debugMsg[100];
                sprintf(debugMsg, "Band %d: energy %.2f > MAX_ENERGY %.2f\n", i, energy, MAX_ENERGY);
                OutputDebugStringA(debugMsg);
                energy = MAX_ENERGY;
            }

            // Находим отношение энергии к максимальной (0.0 - 1.0)
            float ratio = energy / MAX_ENERGY;

            // Вычисляем высоту в пикселях (0 - 300)
            targetHeights[i] = (int)(ratio * MAX_HEIGHT); // MAX_HEIGHT = 300

            // Гарантируем границы
            if (targetHeights[i] < 0) targetHeights[i] = 0;
            if (targetHeights[i] > MAX_HEIGHT) targetHeights[i] = MAX_HEIGHT;
        }
        else {
            targetHeights[i] = 0;
        }
    }
}
*/
/*
void ProcessAudioBuffer(BYTE* audioData, DWORD dataSize, DWORD sampleRate, WORD bitsPerSample, WORD channels) {
    int samples = dataSize / (bitsPerSample / 8) / channels;

    // Преобразуем байты в сэмплы (для 16-битного стерео)
    short* sampleData = (short*)audioData;
    int monoSize = samples;

    // Если стерео - усредняем до моно
    if (channels == 2) {
        monoSize = samples / 2;
        for (int i = 0; i < monoSize && i < FFT_SIZE; i++) {
            // Усредняем левый и правый каналы
            short left = sampleData[i * 2];
            short right = sampleData[i * 2 + 1];
            fftInput[i] = ((float)left + (float)right) / (2.0f * 32768.0f);
        }
    }
    else {
        // Моно - просто нормализуем
        for (int i = 0; i < samples && i < FFT_SIZE; i++) {
            fftInput[i] = sampleData[i] / 32768.0f;
        }
    }

    for (int i = monoSize; i < FFT_SIZE; i++) {
        fftInput[i] = 0.0f;
    }

 //   ApplyWindowFunction(fftInput, FFT_SIZE);
    RealFFT(fftInput, fftOutput, FFT_SIZE);
    GroupIntoBands();
}
*/
/*
void UpdateBars(void) {
    for (int i = 0; i < BANDS; i++) {
        if (barHeights[i] < targetHeights[i]) {
            barHeights[i] += (targetHeights[i] - barHeights[i]) / 8 + 1;
        }
        else {
            barHeights[i] -= (barHeights[i] - targetHeights[i]) / 8 + 1;
        }

        if (barHeights[i] < 0) barHeights[i] = 0;
        if (barHeights[i] > MAX_HEIGHT) barHeights[i] = MAX_HEIGHT;
    }
}*/
/*
void UpdateBars(void) {
    for (int i = 0; i < BANDS; i++) {
        barHeights[i] = targetHeights[i];

        if (barHeights[i] < 0) barHeights[i] = 0;
        else if (barHeights[i] > MAX_HEIGHT) barHeights[i] = MAX_HEIGHT;
    }
}*/

/*
void ProcessAudioBuffer(BYTE* audioData, DWORD dataSize, DWORD sampleRate, WORD bitsPerSample, WORD channels) {
    int samples = dataSize / (bitsPerSample / 8) / channels;
    short* sampleData = (short*)audioData;

    static float fftInputLeft[FFT_SIZE];
    static float fftInputRight[FFT_SIZE];
    static float fftOutputLeft[FFT_SIZE / 2];
    static float fftOutputRight[FFT_SIZE / 2];

    if (channels == 2) {
        for (int j = 0; j < samples / 2 && j < FFT_SIZE; j++) {
            fftInputLeft[j] = sampleData[j * 2] / 32768.0f;
            fftInputRight[j] = sampleData[j * 2 + 1] / 32768.0f;
        }

        for (int j = samples / 2; j < FFT_SIZE; j++) {
            fftInputLeft[j] = 0.0f;
            fftInputRight[j] = 0.0f;
        }

        RealFFT(fftInputLeft, fftOutputLeft, FFT_SIZE);
        RealFFT(fftInputRight, fftOutputRight, FFT_SIZE);

        CalculateBandHeights(fftOutputLeft, targetHeightsLeft);
        CalculateBandHeights(fftOutputRight, targetHeightsRight);
    }
    else {
        for (int j = 0; j < samples && j < FFT_SIZE; j++) {
            fftInputLeft[j] = sampleData[j] / 32768.0f;
        }

        for (int j = samples; j < FFT_SIZE; j++) {
            fftInputLeft[j] = 0.0f;
        }

        RealFFT(fftInputLeft, fftOutputLeft, FFT_SIZE);

        CalculateBandHeights(fftOutputLeft, targetHeightsLeft);
        CalculateBandHeights(fftOutputLeft, targetHeightsRight);
    }

    UpdateBars();
}
*/

/*
void ApplyWindowFunction(float* data, int size) {
    for (int i = 0; i < size; i++) {
        float window = 0.5f * (1.0f - cosf(2.0f * 3.14159265f * i / (size - 1)));
        data[i] *= window;
    }
}*/