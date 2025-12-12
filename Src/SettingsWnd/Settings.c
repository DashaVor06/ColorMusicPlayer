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

    HWND hStaticBars = CreateWindow(L"STATIC", L"Количество столбцов",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        10, 10, 220, 25,
        hwnd, (HMENU)IDC_STATIC_BARS, NULL, NULL
    );
    if (hFont && hStaticBars) {
        SendMessage(hStaticBars, WM_SETFONT, (WPARAM)hFont, TRUE);
    }

    hEditBars = CreateWindow(L"EDIT", NULL,
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER | ES_READONLY,
        10, 40, 220, 25,
        hwnd, (HMENU)IDC_EDIT_BARS, NULL, NULL);
    if (hFont && hEditBars) {
        SendMessage(hEditBars, WM_SETFONT, (WPARAM)hFont, TRUE);
    }

    hSpinBars = CreateWindow(UPDOWN_CLASS, NULL,
        WS_CHILD | WS_VISIBLE | UDS_ALIGNRIGHT | UDS_ARROWKEYS | UDS_SETBUDDYINT,
        220, 40, 20, 25,
        hwnd, (HMENU)IDC_SPIN_BARS, NULL, NULL);

    SendMessage(hSpinBars, UDM_SETBUDDY, (WPARAM)hEditBars, 0);
    SendMessage(hSpinBars, UDM_SETRANGE32, MIN_BANDS, MAX_BANDS);
    SendMessage(hSpinBars, UDM_SETPOS32, 0, BANDS);

    HWND hStaticSpacing = CreateWindow(L"STATIC", L"Расстояние между столбцами",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        10, 70, 220, 25,
        hwnd, (HMENU)IDC_STATIC_SPACING, NULL, NULL
    );
    if (hFont && hStaticSpacing) {
        SendMessage(hStaticSpacing, WM_SETFONT, (WPARAM)hFont, TRUE);
    }

    hEditSpacing = CreateWindow(L"EDIT", NULL,
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER | ES_READONLY,
        10, 100, 220, 25,
        hwnd, (HMENU)IDC_EDIT_SPACING, NULL, NULL);
    if (hFont && hEditSpacing) {
        SendMessage(hEditSpacing, WM_SETFONT, (WPARAM)hFont, TRUE);
    }

    hSpinSpacing = CreateWindow(UPDOWN_CLASS, NULL,
        WS_CHILD | WS_VISIBLE | UDS_ALIGNRIGHT | UDS_ARROWKEYS | UDS_SETBUDDYINT,
        220, 100, 20, 25,
        hwnd, (HMENU)IDC_SPIN_SPACING, NULL, NULL);

    SendMessage(hSpinSpacing, UDM_SETBUDDY, (WPARAM)hEditSpacing, 0);
    SendMessage(hSpinSpacing, UDM_SETRANGE32, MIN_SPACING, MAX_SPACING);
    SendMessage(hSpinSpacing, UDM_SETPOS32, 0, BAR_SPACING);

    hCheckHideLabels = CreateWindow(L"BUTTON", L"Скрыть надписи",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        10, 130, 220, 25,
        hwnd, (HMENU)IDC_CHECK_HIDE_LABELS, NULL, NULL);
    if (hFont && hCheckHideLabels) {
        SendMessage(hCheckHideLabels, WM_SETFONT, (WPARAM)hFont, TRUE);
    }
    SendMessage(hCheckHideLabels, BM_SETCHECK,
        (HIDE) ? BST_CHECKED : BST_UNCHECKED, 0);
  
    hCheckFromCenter = CreateWindow(L"BUTTON", L"Столбцы из центра",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
        10, 160, 220, 25,
        hwnd, (HMENU)IDC_CHECK_FROM_CENTER, NULL, NULL);
    if (hFont && hCheckFromCenter) {
        SendMessage(hCheckFromCenter, WM_SETFONT, (WPARAM)hFont, TRUE);
    }
    SendMessage(hCheckFromCenter, BM_SETCHECK,
        (CENTER) ? BST_CHECKED : BST_UNCHECKED, 0);

    HWND hButton = CreateWindow(L"BUTTON", L"Применить",
        WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        10, 190, 220, 25,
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
                    int NEW_BANDS = (DWORD)SendMessage(hSpinBars, UDM_GETPOS32, 0, 0);
                    if (NEW_BANDS != BANDS) {
                        BANDS = NEW_BANDS;
                        InitializeArrays(BANDS);
                    }
                    int NEW_SPACING = (DWORD)SendMessage(hSpinSpacing, UDM_GETPOS32, 0, 0);
                    if (NEW_SPACING != BAR_SPACING) {
                        BAR_SPACING = NEW_SPACING;
                    }
                    HIDE = (SendMessage(hCheckHideLabels, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
                    CENTER = (SendMessage(hCheckFromCenter, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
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
        case WM_CLOSE: {
            DestroyWindow(hwnd);
            return 0;
        }
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}