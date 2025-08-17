#pragma once
#include <windows.h>
#include <string>

class LoginDialog {
public:
    static bool Show(HWND parent, std::wstring& username, std::wstring& password);
    static std::wstring GetUserDataPath();
private:
    static INT_PTR CALLBACK DialogProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    static std::wstring HashPassword(const std::wstring& password);
    static bool ValidateCredentials(const std::wstring& username, const std::wstring& password);
    static bool CreateUserDataFile();
    
};