#include "Analyzer.h"

#include "../Data/Data.h"
#include "../Complex/ComplexNumbers.h"
#include "../ColorMusicPlayerWnd/ColorMusicPlayer.h"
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
        else if (barHeightsLeft[i] > maxBarHeight) barHeightsLeft[i] = maxBarHeight;

        barHeightsRight[i] = targetHeightsRight[i];
        if (barHeightsRight[i] < 0) barHeightsRight[i] = 0;
        else if (barHeightsRight[i] > maxBarHeight) barHeightsRight[i] = maxBarHeight;
    }
}

void CalculateBandHeights(float* fftData, int* targetHeights) {
    float *bandEnergy = (float*)calloc(BANDS, sizeof(float));
    int *bandCounts = (int*)calloc(BANDS, sizeof(int));

    if (!bandEnergy || !bandCounts) {
        free(bandEnergy);
        free(bandCounts);
        return;
    }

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

            targetHeights[i] = (int)(ratio * maxBarHeight);

            if (targetHeights[i] < 0) targetHeights[i] = 0;
            if (targetHeights[i] > maxBarHeight) targetHeights[i] = maxBarHeight;
        }
        else {
            targetHeights[i] = 0;
        }
    }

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
            StopPlayback();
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