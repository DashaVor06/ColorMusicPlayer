#include "ColorMusicPlayer.h"

#include "../Data/Data.h"
#include "../Resource.h"
#include "../Analyzer/Analyzer.h"
#include "../Loader/Loader.h"

#include <commctrl.h>
#include <stdio.h>
#include <math.h>
#include <mmsystem.h>
#include <stdlib.h>

#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "comctl32.lib")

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
    CreateMainMenu(hwnd);
    hStatusBar = CreateStatusBar(hwnd);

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

void CreateMainMenu(HWND hwnd) {
    HMENU hMenuBar = CreateMenu();
    HMENU hFileMenu = CreatePopupMenu();

    AppendMenu(hFileMenu, MF_STRING, ID_OPEN_FILE, L"&Открыть...");
    AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
    AppendMenu(hFileMenu, MF_STRING, ID_PLAY, L"&Воспроизвести");
    AppendMenu(hFileMenu, MF_STRING, ID_STOP, L"&Остановить");

    AppendMenu(hMenuBar, MF_POPUP, (UINT_PTR)hFileMenu, L"&Файл");

    SetMenu(hwnd, hMenuBar);
}

HWND CreateStatusBar(HWND hwnd) {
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

    RECT rcClient;
    GetClientRect(hwnd, &rcClient);
    int parts[5] = { 60, 160, 280, 450, -1 };
    SendMessage(hwndStatus, SB_SETPARTS, 5, (LPARAM)parts);

    SendMessage(hwndStatus, SB_SETTEXT, 0, (LPARAM)L"Каналы: ");
    SendMessage(hwndStatus, SB_SETTEXT, 1, (LPARAM)L"Частота: ");
    SendMessage(hwndStatus, SB_SETTEXT, 2, (LPARAM)L"Бит в сэмпле: ");
    SendMessage(hwndStatus, SB_SETTEXT, 3, (LPARAM)L"Макс. амплитуда: ");
    SendMessage(hwndStatus, SB_SETTEXT, 4, (LPARAM)L"Средн. амплитуда: ");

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

    swprintf(buffer, 128, L"Макс. амплитуда: %2f", pickAmplitude);
    SendMessage(hStatusBar, SB_SETTEXT, 3, (LPARAM)buffer);

    swprintf(buffer, 128, L"Средн. амплитуда: %2f", rms);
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

void DrawSingleVisualizer(HDC hdc, int x, int y, int width, int height, const char* label, int channel) {
    // Фон визуализатора
    HBRUSH bgBrush = CreateSolidBrush(RGB(240, 240, 240));
    RECT bgRect = { x, y, x + width, y + height };
    FillRect(hdc, &bgRect, bgBrush);
    DeleteObject(bgBrush);

    // Рамка вокруг визуализатора
    HPEN borderPen = CreatePen(PS_SOLID, 1, RGB(200, 200, 200));
    HPEN oldPen = SelectObject(hdc, borderPen);
    SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, x, y, x + width, y + height);
    SelectObject(hdc, oldPen);
    DeleteObject(borderPen);

    // Заголовок канала
    SetTextColor(hdc, RGB(0, 0, 0));
    SetBkMode(hdc, TRANSPARENT);
    RECT labelRect = { x + 10, y + 5, x + width - 10, y + 25 };
    DrawTextA(hdc, label, -1, &labelRect, DT_LEFT);

    // Расчет позиций столбиков
    int totalBarsWidth = BANDS * BAR_WIDTH + (BANDS - 1) * BAR_SPACING;
    int startX = x + (width - totalBarsWidth) / 2;
    int baseY = y + height - 30; // Отступ снизу для подписей

    COLORREF *colors = (COLORREF*)malloc(BANDS * sizeof(COLORREF));
    if (colors == NULL) {
        return;
    }
    colors[0] = RGB(255, 100, 100);
    colors[1] = RGB(255, 180, 100);
    colors[2] = RGB(255, 255, 100);
    colors[3] = RGB(100, 255, 100);
    colors[4] = RGB(100, 100, 255);

    // Рисуем столбики для текущего канала
    for (int i = 0; i < BANDS; i++) {
        int barX = startX + i * (BAR_WIDTH + BAR_SPACING);

        // Получаем высоту столбика для текущего канала
        int barHeight = GetBarHeightForChannel(i, channel);

        // Ограничиваем высоту максимальной доступной
        int maxBarHeight = height - 60; // Минус отступы для заголовка и подписей
        if (barHeight > maxBarHeight) barHeight = maxBarHeight;

        HBRUSH barBrush = CreateSolidBrush(colors[i]);
        RECT barRect = { barX, baseY - barHeight, barX + BAR_WIDTH, baseY };
        FillRect(hdc, &barRect, barBrush);
        DeleteObject(barBrush);

        // Подпись частотного диапазона
        const char**  bandLabels = (const char**)malloc(BANDS * sizeof(const char*));
        if (bandLabels == NULL) {
            return;
        }
        bandLabels[0] = "20-100";
        bandLabels[1] = "100-500";
        bandLabels[2] = "500-2k";
        bandLabels[3] = "2-8k";
        bandLabels[4] = "8k+";

        SetTextColor(hdc, RGB(0, 0, 0));
        SetBkMode(hdc, TRANSPARENT);
        RECT textRect = { barX, baseY + 5, barX + BAR_WIDTH, baseY + 25 };
        DrawTextA(hdc, bandLabels[i], -1, &textRect, DT_CENTER);

        free(bandLabels);
    }

    free(colors);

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

    // Заливаем фон
    HBRUSH bgBrush = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(memDC, &clientRect, bgBrush);
    DeleteObject(bgBrush);

    // Высота для каждого визуализатора
    int visHeight = (height - 100) / 2; // Два визуализатора + отступы

    // Рисуем ЛЕВЫЙ канал (верхний визуализатор)
    DrawSingleVisualizer(memDC, 0, 50, width, visHeight, "Левый канал", 0);

    // Рисуем ПРАВЫЙ канал (нижний визуализатор)
    DrawSingleVisualizer(memDC, 0, 50 + visHeight + 20, width, visHeight, "Правый канал", 1);

    // Статус воспроизведения
    SetTextColor(memDC, RGB(0, 0, 0));
    SetBkMode(memDC, TRANSPARENT);
    const char* status = isPlaying ? "Воспроизведение" : "Остановлено";
    RECT statusRect = { 10, 10, width - 10, 40 };
    DrawTextA(memDC, status, -1, &statusRect, DT_LEFT);

    // Копируем на экран
    BitBlt(hdc, 0, 0, width, height, memDC, 0, 0, SRCCOPY);

    SelectObject(memDC, oldBitmap);
    DeleteObject(memBitmap);
    DeleteDC(memDC);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE: {
        InitializeArrays(BANDS);
    }
    case WM_COMMAND: {
        if (LOWORD(wParam) == ID_OPEN_FILE) {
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
        }
        else if (LOWORD(wParam) == ID_PLAY) {
            if (!isPlaying)
                StartPlayback();
        }
        else if (LOWORD(wParam) == ID_STOP) {
            if (isPlaying)
                StopPlayback();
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
        UpdateBars();
        RECT vizRect;
        GetClientRect(hWnd, &vizRect);
        InvalidateRect(hWnd, &vizRect, FALSE);        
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

        PostQuitMessage(0);
        break;
    }
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}


/*
void DrawVisualizer(HDC hdc) {
    RECT clientRect;
    HWND hwnd = WindowFromDC(hdc);
    GetClientRect(hwnd, &clientRect);

    int width = clientRect.right - clientRect.left;
    int height = clientRect.bottom - clientRect.top;

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBitmap = CreateCompatibleBitmap(hdc, width, height);
    HBITMAP oldBitmap = SelectObject(memDC, memBitmap);

    // ВАЖНО: Сначала заливаем весь буфер белым цветом
    HBRUSH bgBrush = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(memDC, &clientRect, bgBrush);
    DeleteObject(bgBrush);

    // Расчет позиций столбиков
    int totalWidth = BANDS * BAR_WIDTH + (BANDS - 1) * BAR_SPACING;
    int startX = (width - totalWidth) / 2;
    int baseY = height - 70;

    COLORREF colors[BANDS] = {
        RGB(255, 0, 0), RGB(255, 128, 0), RGB(255, 255, 0),
        RGB(0, 255, 0), RGB(0, 0, 255)
    };

    // Рисуем столбики
    for (int i = 0; i < BANDS; i++) {
        int x = startX + i * (BAR_WIDTH + BAR_SPACING);
        int barHeight = barHeights[i];

        HBRUSH barBrush = CreateSolidBrush(colors[i]);
        RECT barRect = { x, baseY - barHeight, x + BAR_WIDTH, baseY };
        FillRect(memDC, &barRect, barBrush);
        DeleteObject(barBrush);

        // Подпись частотного диапазона
        const char* bandLabels[BANDS] = {
            "20-100", "100-500", "500-2k", "2-8k", "8k+"
        };

        SetTextColor(memDC, RGB(0, 0, 0));
        SetBkMode(memDC, TRANSPARENT);
        RECT textRect = { x, baseY + 10, x + BAR_WIDTH, baseY + 30 };
        DrawTextA(memDC, bandLabels[i], -1, &textRect, DT_CENTER);
    }

    // Статус воспроизведения
    SetTextColor(memDC, RGB(0, 0, 0));
    SetBkMode(memDC, TRANSPARENT);
    const char* status = IsPlaying() ? "Воспроизведение" : "Остановлено";
    RECT statusRect = { 10, 10, width - 10, 40 };
    DrawTextA(memDC, status, -1, &statusRect, DT_LEFT);

    // Копируем готовый буфер на экран
    BitBlt(hdc, 0, 0, width, height, memDC, 0, 0, SRCCOPY);

    // ВАЖНО: Правильно восстанавливаем и удаляем объекты
    SelectObject(memDC, oldBitmap);
    DeleteObject(memBitmap);
    DeleteDC(memDC);
}*/