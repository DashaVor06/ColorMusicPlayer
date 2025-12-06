#define _CRT_SECURE_NO_WARNINGS
#include "ColorMusicPlayer.h"

#include "../Data/Data.h"
#include "../Resource.h"
#include "../Analyzer/Analyzer.h"
#include "../Loader/Loader.h"
#include "../SettingsWnd/Settings.h"

#include <commctrl.h>
#include <stdio.h>
#include <math.h>
#include <mmsystem.h>
#include <stdlib.h>

#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "comctl32.lib")

void CreateMyFont(int size) {
    HDC hdc = GetDC(NULL);
    int logPixels = GetDeviceCaps(hdc, LOGPIXELSY);
    ReleaseDC(NULL, hdc);

    hFont = CreateFont(
        -MulDiv(size, logPixels, 72),
        0, 0, 0,
        FW_NORMAL,                
        FALSE, FALSE, FALSE,      
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE,
        L"Segoe UI"
    );
}

void SetSystemFonts(HFONT hFont) {
    LOGFONT lf;
    if (!GetObject(hFont, sizeof(LOGFONT), &lf)) {
        return;
    }

    NONCLIENTMETRICS ncm = { 0 };
    ncm.cbSize = sizeof(NONCLIENTMETRICS);

    if (SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0)) {
        ncm.lfMenuFont = lf;
        ncm.lfCaptionFont = lf;
        ncm.lfMessageFont = lf;

        SystemParametersInfo(SPI_SETNONCLIENTMETRICS, sizeof(ncm), &ncm,
            SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
    }
}

int APIENTRY WinMain(HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    LPSTR    lpCmdLine,
    int       iCmdShow)
{
    WNDCLASSEX wcex;
    HWND hwnd;
    MSG msg;

    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wcex.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    wcex.lpszMenuName = NULL;
    wcex.lpszClassName = L"ColorMusicPlayer";

    if (!RegisterClassEx(&wcex)) {
        MessageBox(NULL, L"Ошибка регистрации класса окна!",
            L"Ошибка", MB_ICONERROR);
        return 0;
    }

    ACCEL accelTable[] = {
        {FVIRTKEY | FCONTROL , 'Q', 1},
    };
    hAccel = CreateAcceleratorTable(accelTable, sizeof(accelTable) / sizeof(ACCEL));

    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    int x = (screenWidth - windowWidth) / 2;
    int y = (screenHeight - windowHeight) / 2;

    hwnd = CreateWindow(
        L"ColorMusicPlayer",
        L"Цветомузыкальный плеер",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        x, y,
        windowWidth, windowHeight,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    CreateMainMenu(hwnd, hFont);
    hStatusBar = CreateStatusBar(hwnd, hFont);

    ShowWindow(hwnd, iCmdShow);
    UpdateWindow(hwnd);

    SetTimer(hwnd, 1, 50, NULL);

    while (GetMessage(&msg, NULL, 0, 0))
    {
        if (!TranslateAccelerator(hwnd, hAccel, &msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int)msg.wParam;
}

void CreateMainMenu(HWND hwnd, HFONT hFont) {
    HMENU hMenuBar = CreateMenu();
    HMENU hFileMenu = CreatePopupMenu();
    HMENU hSettingsMenu = CreatePopupMenu();

    AppendMenu(hFileMenu, MF_STRING, ID_OPEN_FILE, L"&Открыть...");
    AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
    AppendMenu(hFileMenu, MF_STRING, ID_PLAY, L"&Воспроизвести");
    AppendMenu(hFileMenu, MF_STRING, ID_STOP, L"&Остановить");

    AppendMenu(hMenuBar, MF_POPUP, (UINT_PTR)hFileMenu, L"&Файл");
    AppendMenu(hMenuBar, MF_STRING, ID_SETTINGS, L"&Настройки");
    SetMenu(hwnd, hMenuBar); 
}

void UpdateStatusBarParts(HWND hwndStatus) {
    if (!hwndStatus || !IsWindow(hwndStatus)) {
        return;
    }

    HWND hwndParent = GetParent(hwndStatus);
    if (!hwndParent) {
        return;
    }

    RECT rcClient;
    GetClientRect(hwndParent, &rcClient);

    int width = rcClient.right - rcClient.left;
    int partWidth = width / 5;
    int parts[5];

    for (int i = 0; i < 4; i++) {
        parts[i] = (i + 1) * partWidth;
    }
    parts[4] = -1;

    SendMessage(hwndStatus, SB_SETPARTS, 5, (LPARAM)parts);
}

HWND CreateStatusBar(HWND hwnd, HFONT hFont) {
    HWND hwndStatus;
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_BAR_CLASSES;
    InitCommonControlsEx(&icex);

    hwndStatus = CreateWindowEx(
        0,
        STATUSCLASSNAME,
        NULL,
        WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
        0, 0, 0, 0,
        hwnd,
        NULL,
        GetModuleHandle(NULL),
        NULL);

    UpdateStatusBarParts(hwndStatus);

    SendMessage(hwndStatus, SB_SETTEXT, 0, (LPARAM)L"Каналы: ");
    SendMessage(hwndStatus, SB_SETTEXT, 1, (LPARAM)L"Частота: ");
    SendMessage(hwndStatus, SB_SETTEXT, 2, (LPARAM)L"Бит в сэмпле: ");
    SendMessage(hwndStatus, SB_SETTEXT, 3, (LPARAM)L"Макс. амплитуда: ");
    SendMessage(hwndStatus, SB_SETTEXT, 4, (LPARAM)L"Средн. амплитуда: ");
    SendMessage(hwndStatus, WM_SETFONT, (WPARAM)hFont, TRUE);
    return hwndStatus;
}

void ChangeStatusBarValues(WORD channels, DWORD sampleRate, WORD bitsPerSample, float pickAmplitude, float rms) {
    wchar_t buffer[128];

    swprintf(buffer, 128, L"Каналы: %d", channels);
    SendMessage(hStatusBar, SB_SETTEXT, 0, (LPARAM)buffer);

    swprintf(buffer, 128, L"Частота: %lu Гц", sampleRate);
    SendMessage(hStatusBar, SB_SETTEXT, 1, (LPARAM)buffer);

    swprintf(buffer, 128, L"Бит в сэмпле: %d бит", bitsPerSample);
    SendMessage(hStatusBar, SB_SETTEXT, 2, (LPARAM)buffer);

    swprintf(buffer, 128, L"Макс. амплитуда: %.2f", pickAmplitude);
    SendMessage(hStatusBar, SB_SETTEXT, 3, (LPARAM)buffer);

    swprintf(buffer, 128, L"Средн. амплитуда: %.2f", rms);
    SendMessage(hStatusBar, SB_SETTEXT, 4, (LPARAM)buffer);
}

int GetBarHeightForChannel(int band, int channel) {
    if (channel == 0) {
        return barHeightsLeft[band];
    }
    else {
        return barHeightsRight[band];
    }
}

void FormatFrequencyRange(char* buffer, size_t bufferSize, int freq1Hz, int freq2Hz) {
    char freq1Str[20], freq2Str[20];

    if (freq1Hz >= 1000) {
        double freqKHz = freq1Hz / 1000.0;
        snprintf(freq1Str, sizeof(freq1Str), "%.1f", freqKHz);
    }
    else {
        snprintf(freq1Str, sizeof(freq1Str), "%d", freq1Hz);
    }

    if (freq2Hz >= 1000) {
        double freqKHz = freq2Hz / 1000.0;
        snprintf(freq2Str, sizeof(freq2Str), "%.1f", freqKHz);
    }
    else {
        snprintf(freq2Str, sizeof(freq2Str), "%d", freq2Hz);
    }

    if (freq1Hz >= 1000 && freq2Hz >= 1000) {
        snprintf(buffer, bufferSize, "%s-%sк", freq1Str, freq2Str);
    }
    else if (freq1Hz < 1000 && freq2Hz < 1000) {
        snprintf(buffer, bufferSize, "%s-%s", freq1Str, freq2Str);
    }
    else {
        snprintf(buffer, bufferSize, "%d-%d", freq1Hz, freq2Hz);
    }
}

void DrawSingleVisualizer(HDC hdc, int x, int y, int width, int height, const char* label, int channel) {
    HBRUSH bgBrush = CreateSolidBrush(RGB(240, 240, 240));
    RECT bgRect = { x, y, x + width, y + height };
    FillRect(hdc, &bgRect, bgBrush);
    DeleteObject(bgBrush);

    HPEN borderPen = CreatePen(PS_SOLID, 1, RGB(200, 200, 200));
    HPEN oldPen = SelectObject(hdc, borderPen);
    SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, x, y, x + width, y + height);
    SelectObject(hdc, oldPen);
    DeleteObject(borderPen);

    SetTextColor(hdc, RGB(0, 0, 0));
    SetBkMode(hdc, TRANSPARENT);
    RECT labelRect = { x + 10, y + 5, x + width - 10, y + 25 };
    DrawTextA(hdc, label, -1, &labelRect, DT_LEFT);

    int BAR_WIDTH = (width - WIDTH_OFFSET * 2 - BAR_SPACING * (BANDS - 1)) / BANDS;
    int totalBarsWidth = BANDS * BAR_WIDTH + (BANDS - 1) * BAR_SPACING;
    int startX = x + (width - totalBarsWidth) / 2;
    int baseY = y + height - 30;

    for (int i = 0; i < BANDS; i++) {
        int barX = startX + i * (BAR_WIDTH + BAR_SPACING);

        int barHeight = GetBarHeightForChannel(i, channel);

        if (barHeight > 0) {
            maxBarHeight = height - 60;
            if (barHeight > maxBarHeight) barHeight = maxBarHeight;

            HBRUSH barBrush = CreateSolidBrush(RGB(100, 255, 100));
            RECT barRect = { barX, baseY - barHeight, barX + BAR_WIDTH, baseY };
            FillRect(hdc, &barRect, barBrush);
            DeleteObject(barBrush);
        }
        
        char text[50];
        FormatFrequencyRange(text, sizeof(text), bandBoundsHz[i], bandBoundsHz[i + 1]);
        SetTextColor(hdc, RGB(0, 0, 0));
        SetBkMode(hdc, TRANSPARENT);
        RECT textRect = { barX, baseY + 5, barX + BAR_WIDTH, baseY + 25 };
        DrawTextA(hdc, text, -1, &textRect, DT_CENTER);
    }
}

void DrawVisualizer(HDC hdc) {
    RECT clientRect;
    HWND hwnd = WindowFromDC(hdc);
    GetClientRect(hwnd, &clientRect);

    int width = clientRect.right - clientRect.left;
    int height = clientRect.bottom - clientRect.top;

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBitmap = CreateCompatibleBitmap(hdc, width, height);
    HBITMAP oldBitmap = SelectObject(memDC, memBitmap);

    HBRUSH bgBrush = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(memDC, &clientRect, bgBrush);
    DeleteObject(bgBrush);

    int visHeight = (height - 40) / 2;

    HFONT hOldFontMem = NULL;
    if (hFont) {
        hOldFontMem = SelectObject(memDC, hFont);
    }

    DrawSingleVisualizer(memDC, 0, 0, width, visHeight, "Левый канал", 0);
    DrawSingleVisualizer(memDC, 0, visHeight + 10, width, visHeight, "Правый канал", 1);

    if (hOldFontMem) {
        SelectObject(memDC, hOldFontMem);
    }

    BitBlt(hdc, 0, 0, width, height, memDC, 0, 0, SRCCOPY);

    SelectObject(memDC, oldBitmap);
    DeleteObject(memBitmap);
    DeleteDC(memDC);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam){
    switch (message)
    {
        case WM_GETMINMAXINFO:
        {
            MINMAXINFO* mmi = (MINMAXINFO*)lParam;
            mmi->ptMinTrackSize.x = MIN_WIDTH;
            mmi->ptMinTrackSize.y = MIN_HEIGHT;
            return 0;
        }
        case WM_CREATE: {
            InitializeArrays(BANDS);
            CreateMyFont(12);
            SetSystemFonts(hFont);
            return 0;
        }
        case WM_COMMAND: {
            switch (LOWORD(wParam)) {
                case ID_OPEN_FILE: {
                    OPENFILENAME ofn = { 0 };
                    WCHAR filename[MAX_PATH] = { 0 };

                    ofn.lStructSize = sizeof(ofn);
                    ofn.hwndOwner = hWnd;
                    ofn.lpstrFile = filename;
                    ofn.nMaxFile = MAX_PATH;
                    ofn.lpstrFilter = L"WAV Files\0*.wav\0All Files\0*.*\0";
                    ofn.Flags = OFN_FILEMUSTEXIST;

                    if (GetOpenFileName(&ofn)) {
                        if (LoadAudioFile(filename)) {
                            StartPlayback();
                        }
                    }
                    break;
                }
                case ID_PLAY: {
                    if (!isPlaying)
                        StartPlayback();
                    break;
                }
                case ID_STOP: {
                    if (isPlaying)
                        StopPlayback();
                    break;
                }
                case ID_SETTINGS: {
                    WinSettings(hWnd);
                    break;
                }
            }
            break;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            DrawVisualizer(hdc);
            EndPaint(hWnd, &ps);
            break;
        }
        case WM_TIMER: {
            if (isPlaying) {
                UpdateBars();
            }
            RECT vizRect;
            GetClientRect(hWnd, &vizRect);
            InvalidateRect(hWnd, &vizRect, FALSE);
            break;
        }
        case WM_SIZE: {
            windowWidth = LOWORD(lParam);
            windowHeight = HIWORD(lParam);

            SendMessage(hStatusBar, WM_SIZE, 0, 0);
            UpdateStatusBarParts(hStatusBar);
            break;
        }
        case WM_CLOSE:
        case WM_DESTROY: {
            CleanupAudio();
            KillTimer(hWnd, 1);

            free(barHeightsLeft);
            free(barHeightsRight);
            free(targetHeightsLeft);
            free(targetHeightsRight);
            free(bandBounds);

            PostQuitMessage(0);
            break;
        }
        default: {
            return DefWindowProc(hWnd, message, wParam, lParam);
        }  
    }
    return 0;
}