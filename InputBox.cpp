#include "InputBox.h"

bool InputBox(HWND parent, const wchar_t* title, const wchar_t* prompt, wchar_t* buffer, int bufferSize) {
    // Create a simple dialog window
    HWND hDlg = CreateWindowEx(
        WS_EX_DLGMODALFRAME | WS_EX_TOPMOST,
        L"STATIC",
        title,
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        300, 300, 350, 180,
        parent,
        nullptr,
        GetModuleHandle(nullptr),
        nullptr
    );

    if (!hDlg) return false;

    // Add prompt label
    CreateWindow(L"STATIC", prompt,
        WS_CHILD | WS_VISIBLE,
        10, 10, 320, 20,
        hDlg, nullptr, GetModuleHandle(nullptr), nullptr);

    // Add input field
    HWND hEdit = CreateWindow(L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_BORDER,
        10, 40, 320, 25,
        hDlg, (HMENU)1001, GetModuleHandle(nullptr), nullptr);

    // Add OK button
    CreateWindow(L"BUTTON", L"OK",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        80, 80, 80, 30,
        hDlg, (HMENU)IDOK, GetModuleHandle(nullptr), nullptr);

    // Add Cancel button
    CreateWindow(L"BUTTON", L"Cancel",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        180, 80, 80, 30,
        hDlg, (HMENU)IDCANCEL, GetModuleHandle(nullptr), nullptr);

    ShowWindow(hDlg, SW_SHOW);
    SetFocus(hEdit);

    // Message loop for the dialog
    MSG msg;
    bool dialogActive = true;
    bool result = false;

    while (dialogActive && GetMessage(&msg, nullptr, 0, 0)) {
        if (msg.message == WM_COMMAND && msg.hwnd == hDlg) {
            if (LOWORD(msg.wParam) == IDOK) {
                GetWindowText(hEdit, buffer, bufferSize);
                result = (wcslen(buffer) > 0);
                dialogActive = false;
            }
            else if (LOWORD(msg.wParam) == IDCANCEL) {
                result = false;
                dialogActive = false;
            }
        }

        if (msg.hwnd == hDlg && msg.message == WM_CLOSE) {
            dialogActive = false;
        }

        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    DestroyWindow(hDlg);
    return result;
}
