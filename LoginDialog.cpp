#include "LoginDialog.h"
#include <windows.h>
#include <wincrypt.h>
#include <sstream>
#include <fstream>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <shlobj.h>
#include <shlwapi.h> // sometimes useful for path handling


#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "Shell32.lib")

#pragma comment(lib, "crypt32.lib")

// Dialog resource ID (you'll need to add this to resource.h)
#define IDD_LOGIN_DIALOG 3004

// Control IDs (add these to resource.h)
#define IDC_USERNAME_EDIT 4001
#define IDC_PASSWORD_EDIT 4002
#define IDC_LOGIN_BUTTON 4003
#define IDC_CANCEL_BUTTON 4004
#define IDC_CREATE_ACCOUNT_BUTTON 4005

struct LoginData {
    std::wstring* username;
    std::wstring* password;
};

bool LoginDialog::Show(HWND parent, std::wstring& username, std::wstring& password) {
    if (!CreateUserDataFile()) {
        MessageBox(parent, L"Failed to initialize user data system.", L"Error", MB_ICONERROR);
        return false;
    }

    username.clear();
    password.clear();

    LoginData data{ &username, &password };

    INT_PTR result = DialogBoxParam(GetModuleHandle(nullptr),
        MAKEINTRESOURCE(IDD_LOGIN_DIALOG),
        parent,
        DialogProc,
        reinterpret_cast<LPARAM>(&data));

    return (result == IDOK);
}


INT_PTR CALLBACK LoginDialog::DialogProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static std::wstring* pUsername = nullptr;
    static std::wstring* pPassword = nullptr;
    static HWND hUsernameEdit = nullptr;
    static HWND hPasswordEdit = nullptr;

    switch (msg) {
    case WM_INITDIALOG: {
        LoginData* data = reinterpret_cast<LoginData*>(lParam);

        pPassword = data->password;
        pUsername = data->username;

        SetWindowText(hwnd, L"Money Method - Login");

        hUsernameEdit = GetDlgItem(hwnd, IDC_USERNAME_EDIT);
        hPasswordEdit = GetDlgItem(hwnd, IDC_PASSWORD_EDIT);

        // Center the dialog on screen
        RECT rc;
        GetWindowRect(hwnd, &rc);
        int width = rc.right - rc.left;
        int height = rc.bottom - rc.top;
        int screenWidth = GetSystemMetrics(SM_CXSCREEN);
        int screenHeight = GetSystemMetrics(SM_CYSCREEN);
        SetWindowPos(hwnd, HWND_TOP, (screenWidth - width) / 2, (screenHeight - height) / 2, 0, 0, SWP_NOSIZE);

        SetFocus(hUsernameEdit);
        return TRUE;
    }

                      // ADD THESE COLOR HANDLING CASES:
    case WM_CTLCOLORSTATIC: {
        HDC hdcStatic = (HDC)wParam;
        SetTextColor(hdcStatic, RGB(0, 255, 255)); // Cyan text
        SetBkMode(hdcStatic, TRANSPARENT);
        return (INT_PTR)GetStockObject(BLACK_BRUSH);
    }

    case WM_CTLCOLOREDIT: {
        HDC hdcEdit = (HDC)wParam;
        SetTextColor(hdcEdit, RGB(0, 255, 255)); // Cyan text
        SetBkColor(hdcEdit, RGB(0, 0, 0));       // Black background
        return (INT_PTR)GetStockObject(BLACK_BRUSH);
    }

    case WM_CTLCOLORBTN: {
        HDC hdcBtn = (HDC)wParam;
        SetTextColor(hdcBtn, RGB(0, 255, 255)); // Cyan text
        SetBkMode(hdcBtn, TRANSPARENT);
        return (INT_PTR)GetStockObject(BLACK_BRUSH);
    }

    case WM_CTLCOLORDLG: {
        HDC hdcDlg = (HDC)wParam;
        SetBkColor(hdcDlg, RGB(0, 0, 0));       // Black background
        return (INT_PTR)GetStockObject(BLACK_BRUSH);
    }

    case WM_COMMAND: {
        switch (LOWORD(wParam)) {
        case IDC_LOGIN_BUTTON: {
            wchar_t usernameBuf[256];
            wchar_t passwordBuf[256];

            GetWindowText(hUsernameEdit, usernameBuf, 256);
            GetWindowText(hPasswordEdit, passwordBuf, 256);

            *pUsername = usernameBuf;
            *pPassword = passwordBuf;

            if (ValidateCredentials(*pUsername, *pPassword)) {
                EndDialog(hwnd, IDOK);
            }
            else {
                MessageBox(hwnd, L"Invalid username or password.", L"Login Failed", MB_ICONERROR);
            }
            return TRUE;
        }
                             break;

        case IDC_CANCEL_BUTTON:
            EndDialog(hwnd, IDCANCEL);
            return TRUE;

        case IDC_CREATE_ACCOUNT_BUTTON: {
            wchar_t username[256] = { 0 };
            wchar_t password[256] = { 0 };
            wchar_t confirmPassword[256] = { 0 };

            GetWindowText(hUsernameEdit, username, 256);
            GetWindowText(hPasswordEdit, password, 256);

            if (username[0] == L'\0' || password[0] == L'\0') {
                MessageBox(hwnd, L"Please enter both username and password.", L"Account Creation", MB_ICONWARNING);
                return TRUE;
            }

            // Check if username already exists
            std::wstring userDataPath = GetUserDataPath();
            std::wifstream inFile(userDataPath);
            if (inFile.is_open()) {
                std::wstring line;
                while (std::getline(inFile, line)) {
                    if (line.find(std::wstring(username) + L":") == 0) {
                        MessageBox(hwnd, L"Username already exists.", L"Account Creation", MB_ICONWARNING);
                        inFile.close();
                        return TRUE;
                    }
                }
                inFile.close();
            }

            // Add new user
            std::wofstream outFile(userDataPath, std::ios::app);
            if (outFile.is_open()) {
                outFile << username << L":" << HashPassword(password) << L"\n";
                outFile.close();
                MessageBox(hwnd, L"Account created successfully!", L"Account Creation", MB_ICONINFORMATION);
            }
            else {
                MessageBox(hwnd, L"Failed to create account.", L"Account Creation", MB_ICONERROR);
            }
            return TRUE;
        }
        }
        break;
    }

    case WM_CLOSE:
        EndDialog(hwnd, IDCANCEL);
        return TRUE;
    }

    return FALSE;
}

std::wstring LoginDialog::HashPassword(const std::wstring& password) {
    HCRYPTPROV hProv = 0;
    HCRYPTHASH hHash = 0;
    BYTE hash[32]; // SHA-256 output
    DWORD hashLen = sizeof(hash);

    if (!CryptAcquireContext(&hProv, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT))
        return L"";

    if (!CryptCreateHash(hProv, CALG_SHA_256, 0, 0, &hHash)) {
        CryptReleaseContext(hProv, 0);
        return L"";
    }

    CryptHashData(hHash, (BYTE*)password.c_str(), password.size() * sizeof(wchar_t), 0);

    if (CryptGetHashParam(hHash, HP_HASHVAL, hash, &hashLen, 0)) {
        std::wstringstream ss;
        for (DWORD i = 0; i < hashLen; ++i)
            ss << std::hex << std::setw(2) << std::setfill(L'0') << (int)hash[i];
        CryptDestroyHash(hHash);
        CryptReleaseContext(hProv, 0);
        return ss.str();
    }

    CryptDestroyHash(hHash);
    CryptReleaseContext(hProv, 0);
    return L"";
}


bool LoginDialog::ValidateCredentials(const std::wstring& username, const std::wstring& password) {
    std::wstring hashedPassword = HashPassword(password);
    std::wstring userDataPath = GetUserDataPath();

    std::wifstream inFile(userDataPath);
    if (!inFile.is_open()) {
        return false;
    }

    std::wstring line;
    while (std::getline(inFile, line)) {
        size_t colonPos = line.find(L':');
        if (colonPos != std::wstring::npos) {
            std::wstring storedUsername = line.substr(0, colonPos);
            std::wstring storedPassword = line.substr(colonPos + 1);

            if (storedUsername == username && storedPassword == hashedPassword) {
                inFile.close();
                return true;
            }
        }
    }

    inFile.close();
    return false;
}

bool LoginDialog::CreateUserDataFile() {
    std::wstring userDataPath = GetUserDataPath();

    // Check if file exists
    std::wifstream testFile(userDataPath);
    if (testFile.good()) {
        testFile.close();
        return true;
    }

    // Create directory if needed
    std::wstring dirPath = userDataPath.substr(0, userDataPath.find_last_of(L'\\'));
    if (!CreateDirectoryW(dirPath.c_str(), nullptr)) {
        if (GetLastError() != ERROR_ALREADY_EXISTS) {
            return false;
        }
    }

    // Create empty file
    std::wofstream outFile(userDataPath);
        if (!outFile.is_open()) {
            return false;
        }
    outFile.close();
    return true;
}

std::wstring LoginDialog::GetUserDataPath() {
    PWSTR path = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &path))) {
        std::wstring result(path);
        CoTaskMemFree(path);
        return result + L"\\MoneyMethod\\users.dat";
    }
    return L"users.dat"; // fallback
}