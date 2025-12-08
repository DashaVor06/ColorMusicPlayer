#define _CRT_SECURE_NO_WARNINGS
#include "ColorMusicPlayer.h"

#include "../Data/Data.h"
#include "../Resource.h"
#include "../Analyzer/Analyzer.h"
#include "../Loader/Loader.h"
#include "../SettingsWnd/Settings.h"
#include "../Drawer/Drawer.h"
#include "../Registry/Registry.h"

#include <commctrl.h>
#include <stdio.h>
#include <math.h>
#include <mmsystem.h>
#include <stdlib.h>
#include <shellapi.h>
#include <shlwapi.h>  

#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "shlwapi.lib")

/*void SetSystemFonts(HFONT hFont) {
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
}*/

HICON LoadIconToApp()
{
    wchar_t iconPath[MAX_PATH];
    GetModuleFileName(NULL, iconPath, MAX_PATH);
    wchar_t* lastSlash = wcsrchr(iconPath, L'\\');
    if (lastSlash) lastSlash[1] = 0;
    wcscat_s(iconPath, MAX_PATH, L"ColorMusicPlayer.ico");

    return (HICON)LoadImage(NULL, iconPath, IMAGE_ICON, 32, 32, LR_LOADFROMFILE);
}

int APIENTRY WinMain(HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    LPSTR    lpCmdLine,
    int       iCmdShow)
{
    int argc;
    LPWSTR* argv;

    argv = CommandLineToArgvW(GetCommandLineW(), &argc);

    if (argv && argc > 1) {
        for (int i = 1; i < argc; i++) {
            if (argv[i][0] == L'-' || argv[i][0] == L'/') continue;

            if (PathFileExistsW(argv[i])) {
                WCHAR* ext = PathFindExtensionW(argv[i]);
                if (ext && _wcsicmp(ext, L".wav") == 0) {
                    wcscpy_s(strFileName, MAX_PATH, argv[i]);
                    break;
                }
            }
        }
    }

    DWORD temp = 0;
    if (GetParamFromRegistry(hCurrUser, path, paramBands, &temp)) {
        BANDS = (int)temp;
    }
    if (GetParamFromRegistry(hCurrUser, path, paramWidth, &temp)) {
        windowWidth = (int)temp;
    }
    if (GetParamFromRegistry(hCurrUser, path, paramHeight, &temp)) {
        windowHeight = (int)temp;
    }

    WNDCLASSEX wcex;
    HWND hwnd;
    MSG msg;

    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;

    HICON hIcon = LoadIconToApp();
    wcex.hIcon = hIcon;
    wcex.hIconSm = hIcon;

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

    WCHAR windowTitle[256];
    if (strFileName[0]) {
        WCHAR* fileName = wcsrchr(strFileName, L'\\');
        if (!fileName) fileName = wcsrchr(strFileName, L'/');
        if (fileName) fileName++;
        else fileName = strFileName;

        wsprintf(windowTitle, L"Цветомузыкальный плеер - %s", fileName);
    }
    else {
        wcscpy_s(windowTitle, 256, L"Цветомузыкальный плеер");
    }

    hwnd = CreateWindow(
        L"ColorMusicPlayer",
        windowTitle,
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        x, y,
        windowWidth, windowHeight,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    SendMessage(hwnd, WM_SETFONT, (WPARAM)hFont, MAKELPARAM(TRUE, 0));
    if (strFileName[0]) {
        PostMessage(hwnd, WM_COMMAND, MAKEWPARAM(ID_OPEN_FILE_FROM_CMD, 0), (LPARAM)strFileName);
    }
   

    CreateMainMenu(hwnd, hFont);
    hStatusBar = CreateStatusBar(hwnd, hFont);

    ShowWindow(hwnd, iCmdShow);
    UpdateWindow(hwnd);

    SetTimer(hwnd, 1, 50, NULL);

    if (argv) LocalFree(argv);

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
            DragAcceptFiles(hWnd, TRUE);
            InitializeArrays(BANDS);
            CreateMyFont(12);
            return 0;
        }
        case WM_COMMAND: {
            switch (LOWORD(wParam)) {
                case ID_OPEN_FILE_FROM_CMD: {
                    WCHAR* filename = (WCHAR*)lParam;
                    LoadFile(hWnd, filename);
                    break;

                }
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
                        LoadFile(hWnd, filename);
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
        case WM_DROPFILES: {
            HDROP hDrop = (HDROP)wParam;
            WCHAR filename[MAX_PATH];

            UINT fileCount = DragQueryFileW(hDrop, 0xFFFFFFFF, NULL, 0);

            if (fileCount > 0) {
                DragQueryFileW(hDrop, 0, filename, MAX_PATH);

                WCHAR* ext = wcsrchr(filename, L'.');
                if (ext && _wcsicmp(ext, L".wav") == 0) { 
                    LoadFile(hWnd, filename);
                }
                else {
                    MessageBoxW(hWnd, L"Поддерживаются только WAV файлы (.wav)",
                        L"Ошибка", MB_OK | MB_ICONERROR);
                }
            }

            DragFinish(hDrop);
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

            DeleteObject(hFont);

            CreateOrUpdateParam(hCurrUser, path, paramBands, BANDS);
            CreateOrUpdateParam(hCurrUser, path, paramWidth, windowWidth);
            CreateOrUpdateParam(hCurrUser, path, paramHeight, windowHeight);

            PostQuitMessage(0);
            break;
        }
        default: {
            return DefWindowProc(hWnd, message, wParam, lParam);
        }  
    }
    return 0;
}