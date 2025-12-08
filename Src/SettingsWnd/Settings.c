#include "Settings.h"
#include "../Data/Data.h"

#include <commctrl.h>

#pragma comment(lib, "comctl32.lib")

BOOL settingsClassRegistered = FALSE;

void WinSettings(HWND parent)
{
    if (!settingsClassRegistered) {
        WNDCLASS wc = { 0 };
        wc.lpfnWndProc = SettingsProc;
        wc.hInstance = GetModuleHandle(NULL);
        wc.lpszClassName = L"SettingsWindow";
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
        wc.style = CS_HREDRAW | CS_VREDRAW;

        if (!RegisterClass(&wc)) {
            MessageBox(NULL, L"Ошибка регистрации класса окна!",
                L"Ошибка", MB_ICONERROR);
            return;
        }
        settingsClassRegistered = TRUE;
    }
   
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    int x = (screenWidth - settingsWindowWidth) / 2;
    int y = (screenHeight - settingsWindowHeight) / 2;

    HWND hDlg = CreateWindowEx(
        WS_EX_DLGMODALFRAME,
        L"SettingsWindow",
        L"Настройки",
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        x, y,
        settingsWindowWidth, settingsWindowHeight,
        parent,
        NULL,
        GetModuleHandle(NULL),
        NULL
    );

    if (!hDlg) {
        MessageBox(NULL, L"Не удалось создать окно!", L"Ошибка", MB_OK);
        return;
    }

    if (hFont) {
        SendMessage(hDlg, WM_SETFONT, (WPARAM)hFont, TRUE);
    }

    CreateControls(hDlg);

    EnableWindow(parent, FALSE);
    ShowWindow(hDlg, SW_SHOW);
    UpdateWindow(hDlg);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessage(hDlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        if (!IsWindow(hDlg))
            break;
    }

    EnableWindow(parent, TRUE);
    SetFocus(parent);
}

void CreateControls(HWND hwnd) {
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_UPDOWN_CLASS;
    InitCommonControlsEx(&icex);

    hEdit = CreateWindow(L"EDIT", NULL,
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER | ES_READONLY,
        10, 40, 200, 25,
        hwnd, (HMENU)IDC_EDIT, NULL, NULL);
    if (hFont && hEdit) {
        SendMessage(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
    }

    hSpin = CreateWindow(UPDOWN_CLASS, NULL,
        WS_CHILD | WS_VISIBLE | UDS_ALIGNRIGHT | UDS_ARROWKEYS | UDS_SETBUDDYINT,
        210, 40, 20, 25,
        hwnd, (HMENU)IDC_SPIN, NULL, NULL);

    SendMessage(hSpin, UDM_SETBUDDY, (WPARAM)hEdit, 0);
    SendMessage(hSpin, UDM_SETRANGE32, MIN_BANDS, MAX_BANDS);
    SendMessage(hSpin, UDM_SETPOS32, 0, BANDS);

    HWND hButton = CreateWindow(L"BUTTON", L"Применить",
        WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        10, 100, 200, 25,
        hwnd, (HMENU)IDC_BUTTON_OK, NULL, NULL);
    if (hFont && hButton) {
        SendMessage(hButton, WM_SETFONT, (WPARAM)hFont, TRUE);
    }
}

LRESULT CALLBACK SettingsProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_COMMAND: {
            switch (LOWORD(wParam)) {
                case IDC_BUTTON_OK: {
                    int NEW_BANDS = (DWORD)SendMessage(hSpin, UDM_GETPOS32, 0, 0);
                    if (NEW_BANDS != BANDS) {
                        BANDS = NEW_BANDS;
                        InitializeArrays(BANDS);
                    }
                    DestroyWindow(hwnd);
                    return 0;
                }
                case IDOK:
                case IDCANCEL: {
                    DestroyWindow(hwnd);
                    return 0;
                }      
            }
            break;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            HFONT hOldFont = NULL;
            if (hFont) {
                hOldFont = SelectObject(hdc, hFont);
            }

            SetTextColor(hdc, RGB(0, 0, 0));
            SetBkMode(hdc, TRANSPARENT);

            char text[] = "Количество полос";
            RECT rect = { 10, 10, 200, 25 };
            DrawTextA(hdc, text, -1, &rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

            if (hOldFont) {
                SelectObject(hdc, hOldFont);
            }

            ReleaseDC(hwnd, hdc);

            EndPaint(hwnd, &ps);
            return 0;   
        }
        case WM_CLOSE: {
            DestroyWindow(hwnd);
            return 0;
        }
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}