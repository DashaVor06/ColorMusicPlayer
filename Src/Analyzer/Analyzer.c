#include "Analyzer.h"

int barHeights[BANDS] = { 0 };
int targetHeights[BANDS] = { 0 };
float fftInput[FFT_SIZE];
float fftOutput[FFT_SIZE / 2];

HWAVEOUT hWaveOut = NULL;
WAVEHDR waveHeaders[2];
BYTE* audioData = NULL;
DWORD audioDataSize = 0;
DWORD currentPosition = 0;
DWORD sampleRate = 44100;
WORD bitsPerSample = 16;
WORD channels = 2;
BOOL isPlaying = FALSE;

void ApplyWindowFunction(float* data, int size) {
    for (int i = 0; i < size; i++) {
        float window = 0.5f * (1.0f - cosf(2.0f * 3.14159265f * i / (size - 1)));
        data[i] *= window;
    }
}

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
}

void CALLBACK WaveOutProc(HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2) {
    if (uMsg == WOM_DONE) {
        WAVEHDR* hdr = (WAVEHDR*)dwParam1;

        // Обрабатываем данные для визуализации
        if (hdr->dwBufferLength > 0) {
            ProcessAudioBuffer((BYTE*)hdr->lpData, hdr->dwBufferLength, sampleRate, bitsPerSample, channels);
        }

        // Перезапускаем буфер, если еще есть данные
        if (isPlaying && currentPosition < audioDataSize) {
            DWORD bytesLeft = audioDataSize - currentPosition;
            DWORD chunkSize = (bytesLeft < BUFFER_SIZE * sizeof(short) * channels) ?
                bytesLeft : BUFFER_SIZE * sizeof(short) * channels;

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
        else {
            isPlaying = FALSE;
        }

        waveOutUnprepareHeader(hwo, hdr, sizeof(WAVEHDR));
    }
}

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

    ApplyWindowFunction(fftInput, FFT_SIZE);
    RealFFT(fftInput, fftOutput, FFT_SIZE);
    GroupIntoBands();
}

BOOL LoadAudioFile(LPCWSTR filename) {
    CleanupAudio();

    FILE* file = _wfopen(filename, L"rb");
    if (!file) {
        MessageBox(NULL, L"Не удалось открыть файл", L"Ошибка", MB_ICONERROR);
        return FALSE;
    }

    // Читаем RIFF заголовок
    char riffHeader[12];
    if (fread(riffHeader, 1, 12, file) != 12) {
        fclose(file);
        return FALSE;
    }

    // Проверяем сигнатуру
    if (*(DWORD*)(riffHeader + 0) != 0x46464952 || // "RIFF"
        *(DWORD*)(riffHeader + 8) != 0x45564157) { // "WAVE"
        fclose(file);
        MessageBox(NULL, L"Неверный формат WAV файла", L"Ошибка", MB_ICONERROR);
        return FALSE;
    }

    // Ищем chunk с данными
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

    return TRUE;
}

void StartPlayback(void) {
    if (!audioData) {
        MessageBox(NULL, L"Аудиофайл не загружен", L"Ошибка", MB_ICONERROR);
        return;
    }

    if (isPlaying) {
        StopPlayback();
    }

    // Настраиваем формат воспроизведения
    WAVEFORMATEX wfx;
    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = channels;
    wfx.nSamplesPerSec = sampleRate;
    wfx.wBitsPerSample = bitsPerSample;
    wfx.nBlockAlign = channels * bitsPerSample / 8;
    wfx.nAvgBytesPerSec = sampleRate * wfx.nBlockAlign;
    wfx.cbSize = 0;

    // Открываем устройство воспроизведения
    MMRESULT result = waveOutOpen(&hWaveOut, WAVE_MAPPER, &wfx,
        (DWORD_PTR)WaveOutProc, 0, CALLBACK_FUNCTION);

    if (result != MMSYSERR_NOERROR) {
        MessageBox(NULL, L"Не удалось открыть аудиоустройство", L"Ошибка", MB_ICONERROR);
        return;
    }

    // Начинаем воспроизведение
    currentPosition = 0;
    isPlaying = TRUE;

    // Инициализируем waveHeaders
    ZeroMemory(waveHeaders, sizeof(waveHeaders));

    // Запускаем первый буфер
    DWORD chunkSize = (audioDataSize < BUFFER_SIZE * sizeof(short) * channels) ?
        audioDataSize : BUFFER_SIZE * sizeof(short) * channels;

    waveHeaders[0].lpData = (LPSTR)(audioData + currentPosition);
    waveHeaders[0].dwBufferLength = chunkSize;
    waveHeaders[0].dwFlags = 0;

    result = waveOutPrepareHeader(hWaveOut, &waveHeaders[0], sizeof(WAVEHDR));
    if (result != MMSYSERR_NOERROR) {
        waveOutClose(hWaveOut);
        hWaveOut = NULL;
        isPlaying = FALSE;
        return;
    }

    result = waveOutWrite(hWaveOut, &waveHeaders[0], sizeof(WAVEHDR));
    if (result != MMSYSERR_NOERROR) {
        waveOutUnprepareHeader(hWaveOut, &waveHeaders[0], sizeof(WAVEHDR));
        waveOutClose(hWaveOut);
        hWaveOut = NULL;
        isPlaying = FALSE;
        return;
    }

    for (int i = 0; i < 2; i++) {
        if (currentPosition >= audioDataSize) break;

        DWORD bytesLeft = audioDataSize - currentPosition;
        DWORD chunkSize = (bytesLeft < BUFFER_SIZE * sizeof(short) * channels) ?
            bytesLeft : BUFFER_SIZE * sizeof(short) * channels;

        waveHeaders[i].lpData = (LPSTR)(audioData + currentPosition);
        waveHeaders[i].dwBufferLength = chunkSize;
        waveHeaders[i].dwFlags = 0;

        if (waveOutPrepareHeader(hWaveOut, &waveHeaders[i], sizeof(WAVEHDR)) == MMSYSERR_NOERROR) {
            if (waveOutWrite(hWaveOut, &waveHeaders[i], sizeof(WAVEHDR)) == MMSYSERR_NOERROR) {
                currentPosition += chunkSize;
            }
        }
    }
}

void StopPlayback(void) {
    isPlaying = FALSE;
    if (hWaveOut) {
        waveOutReset(hWaveOut);
        waveOutClose(hWaveOut);
        hWaveOut = NULL;
    }
}

BOOL IsPlaying(void) {
    return isPlaying;
}

void CleanupAudio(void) {
    StopPlayback();
    if (audioData) {
        free(audioData);
        audioData = NULL;
    }
    audioDataSize = 0;
}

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
}