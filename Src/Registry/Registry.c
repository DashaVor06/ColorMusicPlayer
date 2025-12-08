#include "Registry.h"

BOOL CreateOrUpdateParam(HKEY hKeyGlobal, const wchar_t* path, const wchar_t* paramName, int paramValue) {
    BOOL result = FALSE;
    DWORD dwDisposition;
    HKEY hKeyLocal;

    LONG lResult = RegCreateKeyEx(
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

        if (RegSetValueEx(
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

    if (lResult != ERROR_SUCCESS) {
        return FALSE;
    }

    lResult = RegQueryValueExW(
        hKeyLocal,
        paramName,
        NULL,
        &dwType,
        (LPBYTE)paramValue,
        &dwSize
    );

    RegCloseKey(hKeyLocal);

    if (lResult != ERROR_SUCCESS) {
        return FALSE;
    }

    if (dwType != REG_DWORD) {
        return FALSE;
    }

    return TRUE;
}