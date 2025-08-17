#include <windows.h>
#include <gdiplus.h>
#include <string>
#pragma comment(lib, "Gdiplus.lib")
#include "TrackerWindow.h"
#include "TrackerWindowRenderer.h"
#include "LoginDialog.h"

using namespace Gdiplus;

extern std::wstring currentUsername;
extern std::wstring currentPassword;

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    // Initialize GDI+
    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    if (GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr) != Ok) {
        MessageBox(nullptr, L"Failed to initialize GDI+.", L"Error", MB_ICONERROR);
        return 1;
    }

    // Show login dialog first
    std::wstring username;
    std::wstring password; // Raw password for LoginDialog (will be hashed inside)

    if (!LoginDialog::Show(nullptr, username, password)) {
        GdiplusShutdown(gdiplusToken);
        return 0; // Exit if login is cancelled or fails
    }

    // Store login info for later use (e.g., Logout)
    currentUsername = username;
    currentPassword = password;

    // Create and show the main app window
    TrackerWindow app;
    if (!app.Create(L"Money Method", WS_OVERLAPPEDWINDOW, 100, 100, 800, 600)) {
        MessageBox(nullptr, L"Failed to create main window.", L"Error", MB_ICONERROR);
        GdiplusShutdown(gdiplusToken);
        return 1;
    }

    app.Show(nCmdShow);

    // Main message loop
    int result = app.Run();

    // Clean up GDI+
    GdiplusShutdown(gdiplusToken);

    return result;
}
