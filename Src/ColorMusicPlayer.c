#include <windows.h>
#include <stdio.h>
#include <math.h>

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

// Функция для чтения и анализа WAV файла
void AnalyzeWavFile(void)
{
    FILE* file;
    errno_t err;
    err = fopen_s(&file, "aplodismentyi.wav", "rb");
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

// Точка входа Windows приложения
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    // Анализируем WAV файл
    AnalyzeWavFile();

    return 0;
}