#include "Try.h"

#include <math.h>

// Функция для чтения и анализа WAV файла
void AnalyzeWavFile(void)
{
    FILE* file;
    errno_t err;
    err = fopen_s(&file, "Resources/aplodismentyi.wav", "rb");
    if (err)
    {
        MessageBox(NULL, L"Failed to open file aplodismentyi.wav", L"Error", MB_OK | MB_ICONERROR);
        return;
    }

    struct WAVHEADER header;
    size_t bytesRead = fread(&header, 1, sizeof(header), file);
    if (bytesRead != sizeof(header))
    {
        MessageBox(NULL, L"Error reading WAV header", L"Error", MB_OK | MB_ICONERROR);
        fclose(file);
        return;
    }

    // Проверка WAV файла
    if (header.chunkId[0] != 'R' || header.chunkId[1] != 'I' ||
        header.chunkId[2] != 'F' || header.chunkId[3] != 'F' ||
        header.format[0] != 'W' || header.format[1] != 'A' ||
        header.format[2] != 'V' || header.format[3] != 'E')
    {
        MessageBox(NULL, L"Invalid WAV file format", L"Error", MB_OK | MB_ICONERROR);
        fclose(file);
        return;
    }

    // Формируем информацию о файле
    char info[512];
    float fDurationSeconds = 1.f * header.subchunk2Size / (header.bitsPerSample / 8) / header.numChannels / header.sampleRate;
    int iDurationMinutes = (int)floor(fDurationSeconds) / 60;
    fDurationSeconds = fDurationSeconds - (iDurationMinutes * 60);

    snprintf(info, sizeof(info),
        "WAV File Analysis:\n\n"
        "Sample rate: %lu Hz\n"
        "Channels: %u\n"
        "Bits per sample: %u\n"
        "Duration: %02d:%02.0f\n\n"
        "File size: %lu bytes\n"
        "Audio format: %s",
        header.sampleRate,
        header.numChannels,
        header.bitsPerSample,
        iDurationMinutes, fDurationSeconds,
        header.chunkSize + 8,
        header.audioFormat == 1 ? "PCM" : "Compressed");

    // Конвертируем в wide string для MessageBox
    wchar_t winfo[1024];
    MultiByteToWideChar(CP_UTF8, 0, info, -1, winfo, sizeof(winfo) / sizeof(winfo[0]));

    MessageBox(NULL, winfo, L"WAV File Information", MB_OK | MB_ICONINFORMATION);
    fclose(file);
}

// Отрисовка
void DrawWaveform(HDC hdc, RECT rect, int audioDataSize, short* audioData) {
    if (audioData == NULL || audioDataSize == 0) return;

    // Создаем перо для рисования
    HPEN hPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 255)); // Синее перо
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);

    MoveToEx(hdc, rect.left, rect.bottom / 2, NULL);
    int step = max(1, (int)(audioDataSize / (rect.right - rect.left)));

    for (int x = rect.left; x < rect.right; ++x) {
        int idx = (x - rect.left) * step;
        if (idx >= audioDataSize) idx = audioDataSize - 1;

        short sample = audioData[idx];
        int y = rect.bottom / 2 - (sample * rect.bottom / 2) / 32768;
        LineTo(hdc, x, y);
    }

    // Восстанавливаем старое перо и удаляем созданное
    SelectObject(hdc, hOldPen);
    DeleteObject(hPen);
}

// Функция загрузки WAV
BOOL LoadWavFile(const char* filename, int audioDataSize, int sampleRate, short* audioData) {
    HMMIO hFile = mmioOpenA((LPSTR)filename, NULL, MMIO_READ | MMIO_ALLOCBUF);
    if (!hFile) return FALSE;

    MMCKINFO riffChunk, fmtChunk, dataChunk;
    riffChunk.fccType = mmioFOURCC('W', 'A', 'V', 'E');
    if (mmioDescend(hFile, &riffChunk, NULL, MMIO_FINDRIFF)) {
        mmioClose(hFile, 0);
        return FALSE;
    }

    fmtChunk.ckid = mmioFOURCC('f', 'm', 't', ' ');
    if (mmioDescend(hFile, &fmtChunk, &riffChunk, MMIO_FINDCHUNK)) {
        mmioClose(hFile, 0);
        return FALSE;
    }

    WAVEFORMATEX wfx;
    mmioRead(hFile, (HPSTR)&wfx, sizeof(wfx));
    sampleRate = wfx.nSamplesPerSec;

    mmioAscend(hFile, &fmtChunk, 0);

    dataChunk.ckid = mmioFOURCC('d', 'a', 't', 'a');
    if (mmioDescend(hFile, &dataChunk, &riffChunk, MMIO_FINDCHUNK)) {
        mmioClose(hFile, 0);
        return FALSE;
    }

    int dataSize = dataChunk.cksize;
    audioDataSize = dataSize / sizeof(short);

    // Освобождаем предыдущие данные, если они есть
    if (audioData != NULL) {
        free(audioData);
    }

    audioData = (short*)malloc(dataSize);
    if (audioData == NULL) {
        mmioClose(hFile, 0);
        return FALSE;
    }

    mmioRead(hFile, (HPSTR)audioData, dataSize);
    mmioClose(hFile, 0);
    return TRUE;
}