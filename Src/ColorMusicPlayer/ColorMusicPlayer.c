#include "ColorMusicPlayer.h"

HACCEL hAccel = NULL;
int windowWidth = 560, windowHeight = 440;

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

    // Добавляем пункты в меню "Файл"
    AppendMenu(hFileMenu, MF_STRING, ID_OPEN_FILE, L"&Открыть...");
    AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
    AppendMenu(hFileMenu, MF_STRING, ID_PLAY, L"&Воспроизвести");
    AppendMenu(hFileMenu, MF_STRING, ID_STOP, L"&Остановить");
    AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
    AppendMenu(hFileMenu, MF_STRING, ID_EXIT, L"&Выход");

    // Добавляем меню "Файл" в главное меню
    AppendMenu(hMenuBar, MF_POPUP, (UINT_PTR)hFileMenu, L"&Файл");

    // Устанавливаем меню для окна
    SetMenu(hwnd, hMenuBar);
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

    // ВАЖНО: Сначала заливаем весь буфер белым цветом
    HBRUSH bgBrush = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(memDC, &clientRect, bgBrush);
    DeleteObject(bgBrush);

    // Расчет позиций столбиков
    int totalWidth = BANDS * BAR_WIDTH + (BANDS - 1) * BAR_SPACING;
    int startX = (width - totalWidth) / 2;
    int baseY = height - 50;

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
}
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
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
            StartPlayback();
        }
        else if (LOWORD(wParam) == ID_STOP) {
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
        InvalidateRect(hWnd, NULL, TRUE);
        /*
        RECT vizRect;
        GetClientRect(hWnd, &vizRect);
        vizRect.top = vizRect.bottom - 400;
        InvalidateRect(hWnd, &vizRect, FALSE);
        */
        break;
    }
    case WM_DESTROY: {
        CleanupAudio();
        KillTimer(hWnd, 1);
        PostQuitMessage(0);
        break;
    }
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}