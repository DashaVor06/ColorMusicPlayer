#include <windows.h>
#include <stdio.h>
#include <math.h>
#include "Analyzer.h"
#pragma comment(lib, "winmm.lib")

HACCEL hAccel = NULL;
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
int windowWidth = 560, windowHeight = 210;

//PlaySoundA("Resources/aplodismentyi.wav", NULL, SND_FILENAME | SND_ASYNC);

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
    wcex.lpszClassName = L"Lab3";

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
        L"Lab3",
        L"Редактор реестра",
        WS_OVERLAPPEDWINDOW,
        x, y,
        windowWidth, windowHeight,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    ShowWindow(hwnd, iCmdShow);
    UpdateWindow(hwnd);

    while (GetMessage(&msg, NULL, 0, 0))
    {
        if (!TranslateAccelerator(hwnd, hAccel, &msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return (int)msg.wParam;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE: {
    
    }
    case WM_COMMAND: {
        
    }
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        EndPaint(hWnd, &ps);
        break;
    }
    case WM_DESTROY: {
        PostQuitMessage(0);
        break;
    }
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}
