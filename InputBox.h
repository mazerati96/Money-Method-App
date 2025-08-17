#pragma once
#include <windows.h>

bool InputBox(HWND hwnd, const wchar_t* title, const wchar_t* prompt, wchar_t* input, int length);
