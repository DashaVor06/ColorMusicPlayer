#pragma once
#include "Windows.h"

void GetParams();
void SetParams();
BOOL CreateOrUpdateParamInRegistry(HKEY hKeyGlobal, const wchar_t* path, const wchar_t* paramName, int paramValue);
BOOL GetParamFromRegistry(HKEY hKeyGlobal, const wchar_t* path, const wchar_t* paramName, DWORD* paramValue);

