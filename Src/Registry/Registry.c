#include "Registry.h"
#include "../Data/Data.h"

void GetParams() {
    DWORD temp = 0;
    if (GetParamFromRegistry(hCurrUser, path, paramBands, &temp)) {
        BANDS = (int)temp;
    }
    if (GetParamFromRegistry(hCurrUser, path, paramSpacing, &temp)) {
        BAR_SPACING = (int)temp;
    }
    if (GetParamFromRegistry(hCurrUser, path, paramWidth, &temp)) {
        windowWidth = (int)temp;
    }
    if (GetParamFromRegistry(hCurrUser, path, paramHeight, &temp)) {
        windowHeight = (int)temp;
    }
    if (GetParamFromRegistry(hCurrUser, path, paramHide, &temp)) {
        HIDE = (int)temp;
    }
    if (GetParamFromRegistry(hCurrUser, path, paramCenter, &temp)) {
        CENTER = (int)temp;
    }
}

void SetParams() {
    CreateOrUpdateParamInRegistry(hCurrUser, path, paramBands, BANDS);
    CreateOrUpdateParamInRegistry(hCurrUser, path, paramSpacing, BAR_SPACING);
    CreateOrUpdateParamInRegistry(hCurrUser, path, paramWidth, windowWidth);
    CreateOrUpdateParamInRegistry(hCurrUser, path, paramHeight, windowHeight);
    CreateOrUpdateParamInRegistry(hCurrUser, path, paramHide, HIDE);
    CreateOrUpdateParamInRegistry(hCurrUser, path, paramCenter, CENTER);
}

BOOL CreateOrUpdateParamInRegistry(HKEY hKeyGlobal, const wchar_t* path, const wchar_t* paramName, int paramValue) {
    BOOL result = FALSE;
    DWORD dwDisposition;
    HKEY hKeyLocal;

    LONG lResult = RegCreateKeyExW(
        hKeyGlobal,
        path,
        0,
        NULL,
        REG_OPTION_NON_VOLATILE,
        KEY_WRITE,
        NULL,
        &hKeyLocal,
        &dwDisposition
    );

    if (lResult == ERROR_SUCCESS) {
        DWORD dwValue = (DWORD)paramValue;

        if (RegSetValueExW(
            hKeyLocal,
            paramName,
            0,
            REG_DWORD,
            (const BYTE*)&dwValue,
            sizeof(DWORD)
        ) == ERROR_SUCCESS) {
            result = TRUE;
        }

        RegCloseKey(hKeyLocal);
    }

    return result;
}

BOOL GetParamFromRegistry(HKEY hKeyGlobal, const wchar_t* path, const wchar_t* paramName, DWORD* paramValue) {
    BOOL Result = FALSE;
    HKEY hKeyLocal = NULL;
    DWORD dwType = 0;
    DWORD dwSize = sizeof(DWORD);

    LONG lResult = RegOpenKeyExW(
        hKeyGlobal,
        path,
        0,
        KEY_READ,
        &hKeyLocal
    );

    if (lResult == ERROR_SUCCESS) {
        lResult = RegQueryValueExW(
            hKeyLocal,
            paramName,
            NULL,
            &dwType,
            (LPBYTE)paramValue,
            &dwSize
        );

        RegCloseKey(hKeyLocal);

        if (lResult == ERROR_SUCCESS && dwType == REG_DWORD) {
            Result = TRUE;
        }
    }

    return Result;    
}