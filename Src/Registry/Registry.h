#pragma once
#include "Windows.h"

BOOL CreateOrUpdateParam(HKEY hKeyGlobal, const wchar_t* path, const wchar_t* paramName, int paramValue);
BOOL GetParamFromRegistry(HKEY hKeyGlobal, const wchar_t* path, const wchar_t* paramName, DWORD* paramValue);