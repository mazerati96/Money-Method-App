#include <windows.h>
#include <map>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <limits>
#include <algorithm>
#include <gdiplus.h>
#include <shlobj.h>
#include <commdlg.h>
#include "TrackerWindowRenderer.h"

#pragma comment (lib,"Gdiplus.lib")
using namespace Gdiplus;
#include "FinancialAssistant.h"
#include "VisualizationHelper.h"
#include "TrackerWindow.h"
#include "Transaction.h"
#include "resource.h"
#include "InputBox.h"
#include "LoginDialog.h"
#include <uxtheme.h>
#pragma comment(lib, "uxtheme.lib")

std::wstring currentUsername;
std::wstring currentPassword;

// Forward declarations for window procedures
LRESULT CALLBACK GraphWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK PieChartWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK CustomMessageProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
UINT_PTR CALLBACK FileDialogHookProc(HWND hdlg, UINT uiMsg, WPARAM wParam, LPARAM lParam);
//LRESULT CALLBACK TransactionHistoryProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

HBRUSH hBlackBrush = CreateSolidBrush(RGB(0, 0, 0));
//helper functions for CSV encryption/decryption
std::string EncryptDecryptData(const std::string& data, const std::string& key) {
    std::string result = data;
    for (size_t i = 0; i < result.size(); ++i) {
        result[i] ^= key[i % key.size()];
    }
    return result;
}

// Convert wide string to UTF-8 for encryption
std::string WideToUtf8(const std::wstring& wstr) {
    if (wstr.empty()) return std::string();
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string strTo(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
    return strTo;
}

// Create user-specific filename with username
std::wstring GetUserSpecificCSVPath(const std::wstring& baseFileName) {
    std::wstring userFileName = currentUsername + L"_" + baseFileName;

    // Get Documents folder path
    WCHAR documentsPath[MAX_PATH];
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_MYDOCUMENTS, nullptr, 0, documentsPath))) {
        std::wstring folderPath = std::wstring(documentsPath) + L"\\MoneyMethod";
        // Create directory if it doesn't exist
        CreateDirectoryW(folderPath.c_str(), nullptr);
        return folderPath + L"\\" + userFileName;
    }
    return userFileName; // Fallback to current directory
}

std::wstring Utf8ToWide(const std::string& utf8Str) {
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, utf8Str.c_str(), (int)utf8Str.length(), nullptr, 0);
    std::wstring wideStr(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, utf8Str.c_str(), (int)utf8Str.length(), &wideStr[0], size_needed);
    return wideStr;
}

void TrackerWindow::SetTabOrder() {
    // Set proper tab order for controls in logical left-to-right, top-to-bottom order
    // The order should match the visual layout of your interface

    // Get all the controls we want to tab through (in the desired order)
    HWND controls[] = {
        inputAmount,                                    // Amount input (top left)
        categoryCombo,                                  // Category dropdown (next to amount)
        GetDlgItem(hwnd, IDC_ADD_INCOME),              // Add Income button
        GetDlgItem(hwnd, IDC_ADD_EXPENSE),             // Add Expense button
        inputDescription,                               // Description input (below amount)
        inputBudget,                                    // Budget input (below description)
        
        GetDlgItem(hwnd, IDC_SET_BUDGET),              // Set Budget button
        GetDlgItem(hwnd, IDC_SAVE),                    // Save button
        GetDlgItem(hwnd, IDC_LOAD),                    // Load button
        GetDlgItem(hwnd, IDC_RESET_DATA),              // Reset button
        GetDlgItem(hwnd, IDC_SUMMARY),                 // Summary button
        GetDlgItem(hwnd, IDC_GRAPH),                   // Bar Chart button
        GetDlgItem(hwnd, IDC_PIE_CHART),               // Pie Chart button
        GetDlgItem(hwnd, IDC_HISTORY),                 // History button
        GetDlgItem(hwnd, IDC_BUDGET_PROGRESS),         // Budget Progress button
        GetDlgItem(hwnd, IDC_UPDATE_CSV),              // Update CSV button
        GetDlgItem(hwnd, IDC_EXPORT_CSV),              // Export CSV button
        GetDlgItem(hwnd, IDC_IMPORT_CSV),              // Import CSV button
        GetDlgItem(hwnd, IDC_SET_CATEGORY_BUDGET),     // Category Budget button
        GetDlgItem(hwnd, IDC_DEBUG_PATH),              // Show Path button
        GetDlgItem(hwnd, IDC_TREND_ANALYSIS),          // Trends button
        GetDlgItem(hwnd, IDC_AI_ASSISTANT),            // AI Assistant button
        GetDlgItem(hwnd, IDC_AI_SUMMARY),              // AI Summary button
        GetDlgItem(hwnd, IDC_VIEW_CATEGORY_BUDGETS),   // View Budgets button
        GetDlgItem(hwnd, ID_LOGOUT_BUTTON)             // Logout button (last)
    };

    // Set the tab order by using SetWindowPos with the previous control as the insert point
    HWND prevControl = HWND_TOP;  // Start at the top of the Z-order

    for (int i = 0; i < sizeof(controls) / sizeof(controls[0]); ++i) {
        if (controls[i] && IsWindow(controls[i])) {
            // Set this control after the previous one in the tab order
            SetWindowPos(controls[i], prevControl, 0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            prevControl = controls[i];
        }
    }
}

struct CustomMessageData {
    std::wstring message;
    std::wstring title;
    UINT type;
    int result;
};

void ShowMessage(HWND hwnd, const std::wstring& message, const std::wstring& title, UINT type = MB_OK) {
    // Register custom message dialog class if needed
    static bool registered = false;
    if (!registered) {
        WNDCLASS wc = {};
        wc.lpfnWndProc = CustomMessageProc;
        wc.hInstance = GetModuleHandle(nullptr);
        wc.lpszClassName = L"CustomMessageDialog";
        wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClass(&wc);
        registered = true;
    }

    // Create message data structure
    CustomMessageData msgData;
    msgData.message = message;
    msgData.title = title;
    msgData.type = type;
    msgData.result = IDCANCEL;

    // Create modal dialog
    HWND hDialog = CreateWindowEx(
        WS_EX_DLGMODALFRAME | WS_EX_TOPMOST,
        L"CustomMessageDialog",
        title.c_str(),
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, 400, 200,
        hwnd, nullptr, GetModuleHandle(nullptr), &msgData
    );

    if (hDialog) {
        EnableWindow(hwnd, FALSE);
        ShowWindow(hDialog, SW_SHOW);
        SetForegroundWindow(hDialog);
        SetActiveWindow(hDialog);

        // FIXED: Proper modal dialog message loop
        MSG msg;
        while (IsWindow(hDialog)) {
            BOOL bRet = GetMessage(&msg, nullptr, 0, 0);
            if (bRet == 0 || bRet == -1) break; // WM_QUIT or error

            // FIXED: Use IsDialogMessage for proper keyboard handling
            if (!IsDialogMessage(hDialog, &msg)) {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }

        EnableWindow(hwnd, TRUE);
        SetForegroundWindow(hwnd);
    }
}

LRESULT CALLBACK CustomMessageProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static CustomMessageData* pData = nullptr;
    static HWND hOKButton = nullptr;
    static HWND hYesButton = nullptr;
    static HWND hNoButton = nullptr;

    switch (msg) {
    case WM_CREATE: {
        pData = (CustomMessageData*)((CREATESTRUCT*)lParam)->lpCreateParams;

        // Create message text
        CreateWindow(L"STATIC", pData->message.c_str(),
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            20, 30, 360, 80, hwnd, nullptr, nullptr, nullptr);

        // Create appropriate buttons based on type
        if (pData->type == MB_YESNO || pData->type == (MB_YESNO | MB_ICONWARNING)) {
            hYesButton = CreateWindow(L"BUTTON", L"Yes",
                WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON | WS_TABSTOP,
                120, 130, 70, 30, hwnd, (HMENU)IDYES, nullptr, nullptr);
            hNoButton = CreateWindow(L"BUTTON", L"No",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
                210, 130, 70, 30, hwnd, (HMENU)IDNO, nullptr, nullptr);
            SetFocus(hYesButton); // Set focus to Yes button
        }
        else {
            hOKButton = CreateWindow(L"BUTTON", L"OK",
                WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON | WS_TABSTOP,
                165, 130, 70, 30, hwnd, (HMENU)IDOK, nullptr, nullptr);
            SetFocus(hOKButton); // Set focus to OK button
        }

        return 0;
    }

    case WM_KEYDOWN: {
        switch (wParam) {
        case VK_RETURN: {
            // Send click to the currently focused button
            HWND hFocused = GetFocus();
            if (hFocused && (hFocused == hOKButton || hFocused == hYesButton || hFocused == hNoButton)) {
                SendMessage(hwnd, WM_COMMAND, (WPARAM)GetDlgCtrlID(hFocused), (LPARAM)hFocused);
            }
            else {
                // Default behavior - press the default button
                if (pData->type == MB_YESNO || pData->type == (MB_YESNO | MB_ICONWARNING)) {
                    SendMessage(hwnd, WM_COMMAND, IDYES, 0);
                }
                else {
                    SendMessage(hwnd, WM_COMMAND, IDOK, 0);
                }
            }
            return 0;
        }

        case VK_ESCAPE:
            if (pData) pData->result = IDCANCEL;
            DestroyWindow(hwnd);
            return 0;

        case VK_TAB: {
            // Handle tab navigation manually
            if (pData->type == MB_YESNO || pData->type == (MB_YESNO | MB_ICONWARNING)) {
                HWND hFocus = GetFocus();
                if (hFocus == hYesButton) {
                    SetFocus(hNoButton);
                }
                else {
                    SetFocus(hYesButton);
                }
            }
            // For single OK button, tab does nothing
            return 0;
        }
        }
        break;
    }

                   // Handle WM_GETDLGCODE to make the dialog accept all keys
    case WM_GETDLGCODE:
        return DLGC_WANTALLKEYS;

    case WM_COMMAND: {
        switch (LOWORD(wParam)) {
        case IDOK:
        case IDYES:
        case IDNO:
        case IDCANCEL:
            if (pData) pData->result = LOWORD(wParam);
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdcStatic = (HDC)wParam;
        SetTextColor(hdcStatic, RGB(0, 255, 255));
        SetBkMode(hdcStatic, TRANSPARENT);
        return (LRESULT)GetStockObject(BLACK_BRUSH);
    }

    case WM_CLOSE:
    case WM_DESTROY:
        if (pData) pData->result = IDCANCEL;
        // FIXED: Don't call PostQuitMessage here - this closes the entire app!
        // The message loop in ShowMessage() will detect when the window is destroyed
        return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}
bool TrackerWindow::Create(LPCWSTR title, DWORD style, int x, int y, int width, int height) {
    // Set up data file path
    WCHAR appDataPath[MAX_PATH];
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, appDataPath))) {
        std::wstring folderPath = std::wstring(appDataPath) + L"\\MoneyMethod";
        // Create directory if it doesn't exist
        if (!CreateDirectoryW(folderPath.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) {
            // If creation fails and it's not because directory exists, fall back to local
            dataFilePath = L"moneydata.txt";
        }
        else {
            dataFilePath = folderPath + L"\\moneydata.txt";
        }
    }
    else {
        dataFilePath = L"moneydata.txt"; // Fallback
    }

    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = L"MoneyMethodWindowClass";
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    RegisterClass(&wc);

    hwnd = CreateWindowEx(
        0, wc.lpszClassName, title, style | WS_CLIPCHILDREN,
        x, y, width, height, nullptr, nullptr, GetModuleHandle(nullptr), this);

    return hwnd != nullptr;
}

// UPDATED SaveData() function - Replace your existing one
void TrackerWindow::SaveData() {
    std::wstring userDataPath = LoginDialog::GetUserDataPath();
    userDataPath = userDataPath.substr(0, userDataPath.find_last_of(L'\\')) + L"\\" + currentUsername + L"_data.txt";

    // Create the data content as a string first
    std::wstringstream dataStream;

    // Add user verification header
    dataStream << L"USER:" << currentUsername << L'\n';

    // Save basic values
    dataStream << balance << L'\n' << budget << L'\n';

    // Save number of category budgets first
    dataStream << categoryBudgets.size() << L'\n';

    // Save category budgets
    for (const auto& [category, goal] : categoryBudgets) {
        dataStream << category << L'\n'
            << goal.budgetAmount << L'\n'
            << goal.spentAmount << L'\n';
    }

    // Save number of transactions
    dataStream << transactions.size() << L'\n';

    // Save transactions
    for (const auto& tx : transactions) {
        dataStream << tx.type << L'\n' << tx.amount << L'\n' << tx.category << L'\n'
            << tx.date << L'\n' << tx.description << L'\n';
    }

    // Convert to UTF-8 and encrypt
    std::string utf8Content = WideToUtf8(dataStream.str());
    std::string encryptionKey = WideToUtf8(currentPassword + currentUsername + L"_datafile");
    std::string encryptedContent = EncryptDecryptData(utf8Content, encryptionKey);

    // Write encrypted content to file
    std::ofstream file(userDataPath, std::ios::binary | std::ios::trunc);
    if (!file.is_open()) {
        ShowMessage(hwnd, L"Failed to create data file!", L"Save Error", MB_ICONERROR);
        return;
    }

    file.write(encryptedContent.c_str(), encryptedContent.size());
    file.close();

    ShowMessage(hwnd, L"Encrypted data saved successfully!\nYour data is protected and only accessible with your login credentials.", L"Save Complete");
}

// UPDATED LoadData() function - Replace your existing one
void TrackerWindow::LoadData() {
    std::wstring userDataPath = LoginDialog::GetUserDataPath();
    userDataPath = userDataPath.substr(0, userDataPath.find_last_of(L'\\')) + L"\\" + currentUsername + L"_data.txt";

    // Check if file exists
    std::ifstream file(userDataPath, std::ios::binary);
    if (!file.is_open()) {
        ShowMessage(hwnd, L"No existing data file found for this user.", L"Load Info");
        return;
    }

    // Read encrypted file content
    std::string encryptedContent((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();

    if (encryptedContent.empty()) {
        ShowMessage(hwnd, L"Data file is empty or corrupted.", L"Load Error", MB_ICONWARNING);
        return;
    }

    // Try to decrypt with current user credentials
    std::string encryptionKey = WideToUtf8(currentPassword + currentUsername + L"_datafile");
    std::string decryptedContent = EncryptDecryptData(encryptedContent, encryptionKey);

    // Convert back to wide string
    std::wstring content = Utf8ToWide(decryptedContent);

    // Verify if decryption was successful by checking for user header
    if (content.find(L"USER:" + currentUsername) == std::wstring::npos) {
        ShowMessage(hwnd, L"Data file access denied!\nThis file doesn't belong to the current user or the password has changed.\nPlease ensure you're logged in with the correct credentials.", L"Access Denied", MB_ICONWARNING);
        return;
    }

    // Clear current data
    transactions.clear();
    categoryBudgets.clear();
    balance = 0.0;
    budget = 0.0;

    try {
        std::wstringstream ss(content);
        std::wstring line;

        // Skip user header line
        std::getline(ss, line); // Skip "USER:username" line

        // Load basic values
        std::getline(ss, line);
        balance = std::wcstod(line.c_str(), nullptr);

        std::getline(ss, line);
        budget = std::wcstod(line.c_str(), nullptr);

        // Load category budgets count
        std::getline(ss, line);
        size_t budgetCount = std::wcstoul(line.c_str(), nullptr, 10);

        // Load category budgets
        for (size_t i = 0; i < budgetCount; ++i) {
            std::wstring category;
            double budgetAmount, spentAmount;

            std::getline(ss, category);
            std::getline(ss, line);
            budgetAmount = std::wcstod(line.c_str(), nullptr);
            std::getline(ss, line);
            spentAmount = std::wcstod(line.c_str(), nullptr);

            if (!category.empty()) {
                BudgetGoal goal;
                goal.category = category;
                goal.budgetAmount = budgetAmount;
                goal.spentAmount = spentAmount;
                categoryBudgets[category] = goal;
            }
        }

        // Load transaction count
        std::getline(ss, line);
        size_t transactionCount = std::wcstoul(line.c_str(), nullptr, 10);

        // Load transactions
        for (size_t i = 0; i < transactionCount; ++i) {
            Transaction tx;

            std::getline(ss, tx.type);
            std::getline(ss, line);
            tx.amount = std::wcstod(line.c_str(), nullptr);
            std::getline(ss, tx.category);
            std::getline(ss, tx.date);
            std::getline(ss, tx.description);

            if (!tx.type.empty()) {
                transactions.push_back(tx);
            }
        }

        UpdateLabels();
        ShowMessage(hwnd, L"Encrypted data loaded successfully!\nAll your financial information has been restored.", L"Load Complete");
    }
    catch (...) {
        ShowMessage(hwnd, L"Error reading encrypted data file!\nThe file may be corrupted or from an incompatible version.", L"Load Error", MB_ICONERROR);

        // Reset to safe state
        transactions.clear();
        categoryBudgets.clear();
        balance = 0.0;
        budget = 0.0;
        UpdateLabels();
    }
}

// UPDATED ResetData() function - Also make it user-specific and secure
void TrackerWindow::ResetData() {
    if (MessageBox(hwnd, L"Are you sure you want to reset ALL data?\nThis includes transactions, budgets, and category budgets!\nThis cannot be undone!",
        L"Confirm Reset", MB_YESNO | MB_ICONWARNING) != IDYES) {
        return;
    }

    // Clear memory
    balance = 0.0;
    budget = 0.0;
    transactions.clear();
    categoryBudgets.clear();

    // Create fresh empty encrypted file with user header
    std::wstring userDataPath = LoginDialog::GetUserDataPath();
    userDataPath = userDataPath.substr(0, userDataPath.find_last_of(L'\\')) + L"\\" + currentUsername + L"_data.txt";

    // Create minimal encrypted content
    std::wstringstream dataStream;
    dataStream << L"USER:" << currentUsername << L'\n';
    dataStream << L"0.0\n0.0\n0\n0\n"; // Balance, budget, 0 category budgets, 0 transactions

    // Encrypt and save
    std::string utf8Content = WideToUtf8(dataStream.str());
    std::string encryptionKey = WideToUtf8(currentPassword + currentUsername + L"_datafile");
    std::string encryptedContent = EncryptDecryptData(utf8Content, encryptionKey);

    std::ofstream file(userDataPath, std::ios::binary | std::ios::trunc);
    if (file.is_open()) {
        file.write(encryptedContent.c_str(), encryptedContent.size());
        file.close();
    }

    // Reset UI
    UpdateLabels();
    SetWindowText(inputAmount, L"");
    SetWindowText(inputBudget, L"");
    if (inputDescription) SetWindowText(inputDescription, L"");

    ShowMessage(hwnd, L"All data has been securely reset.\nYour encrypted data file has been recreated.", L"Reset Complete");
}

void TrackerWindow::Show(int nCmdShow) {
    if (hwnd) {
        ShowWindow(hwnd, nCmdShow);
        UpdateWindow(hwnd);
    }
}

// Add this helper method to manually find tab stops if GetNextDlgTabItem fails:
HWND TrackerWindow::FindNextTabStop(HWND hCurrent, bool bPrevious) {
    // Get all child windows
    std::vector<HWND> tabStops;

    EnumChildWindows(hwnd, [](HWND hChild, LPARAM lParam) -> BOOL {
        std::vector<HWND>* pTabStops = (std::vector<HWND>*)lParam;

        // Check if control has WS_TABSTOP and is visible and enabled
        LONG style = GetWindowLong(hChild, GWL_STYLE);
        if ((style & WS_TABSTOP) && (style & WS_VISIBLE) && IsWindowEnabled(hChild)) {
            pTabStops->push_back(hChild);
        }
        return TRUE;
        }, (LPARAM)&tabStops);

    if (tabStops.empty()) return nullptr;

    // Find current control in the list
    auto it = std::find(tabStops.begin(), tabStops.end(), hCurrent);

    if (it == tabStops.end()) {
        // Current control not found, return first one
        return tabStops[0];
    }

    // Move to next/previous
    if (bPrevious) {
        if (it == tabStops.begin()) {
            return tabStops.back(); // Wrap to end
        }
        else {
            return *(--it);
        }
    }
    else {
        if (++it == tabStops.end()) {
            return tabStops[0]; // Wrap to beginning
        }
        else {
            return *it;
        }
    }
}

int TrackerWindow::Run() {
    MSG msg = {};

    while (GetMessage(&msg, nullptr, 0, 0)) {
        // Handle tab navigation for the main window
        if (msg.hwnd == hwnd || IsChild(hwnd, msg.hwnd)) {
            // Check if it's a dialog-style key message
            if (msg.message == WM_KEYDOWN) {
                switch (msg.wParam) {
                case VK_TAB: {
                    // Get current focused control
                    HWND hFocus = GetFocus();

                    // DEBUG: Show current focus
#ifdef _DEBUG
                    wchar_t className[64] = L"";
                    if (hFocus) {
                        GetClassName(hFocus, className, 64);
                        LONG_PTR id = GetWindowLongPtr(hFocus, GWLP_ID);
                        OutputDebugStringW((L"Current focus: " + std::to_wstring(id) + L" (" + std::wstring(className) + L")\n").c_str());
                    }
#endif

                    // Determine direction (Shift+Tab = backward)
                    bool bPrevious = (GetKeyState(VK_SHIFT) & 0x8000) != 0;

                    // Get next/previous control
                    HWND hNext = GetNextDlgTabItem(hwnd, hFocus, bPrevious);

#ifdef _DEBUG
                    if (hNext) {
                        GetClassName(hNext, className, 64);
                        LONG_PTR nextId = GetWindowLongPtr(hNext, GWLP_ID);
                        OutputDebugStringW((L"Next focus: " + std::to_wstring(nextId) + L" (" + std::wstring(className) + L")\n").c_str());
                    }
#endif

                    if (hNext && hNext != hFocus) {
                        SetFocus(hNext);
                        continue; // Skip normal processing
                    }
                    else {
                        // If GetNextDlgTabItem failed, manually find next tabstop
                        HWND hManualNext = FindNextTabStop(hFocus, bPrevious);
                        if (hManualNext && hManualNext != hFocus) {
                            SetFocus(hManualNext);
                            continue;
                        }
                    }
                    break;
                }
                case VK_RETURN: {
                    // Handle Enter key on focused control
                    HWND hFocus = GetFocus();
                    if (hFocus) {
                        // Check if it's a button
                        wchar_t className[64];
                        GetClassName(hFocus, className, 64);
                        if (_wcsicmp(className, L"BUTTON") == 0) {
                            // Send button click
                            LONG_PTR controlId = GetWindowLongPtr(hFocus, GWLP_ID);
                            SendMessage(hwnd, WM_COMMAND, MAKEWPARAM(controlId, BN_CLICKED), (LPARAM)hFocus);
                            continue;
                        }
                        else if (_wcsicmp(className, L"EDIT") == 0) {
                            // For edit controls, find default button and click it
                            HWND hDefaultBtn = nullptr;

                            // Check which edit control has focus and determine appropriate action
                            LONG_PTR editId = GetWindowLongPtr(hFocus, GWLP_ID);

                            if (editId == IDC_INPUT_AMOUNT) {
                                // If amount field, default to Add Expense
                                hDefaultBtn = GetDlgItem(hwnd, IDC_ADD_EXPENSE);
                            }
                            else if (editId == IDC_INPUT_BUDGET) {
                                // If budget field, click Set Budget
                                hDefaultBtn = GetDlgItem(hwnd, IDC_SET_BUDGET);
                            }

                            if (hDefaultBtn) {
                                SendMessage(hwnd, WM_COMMAND,
                                    MAKEWPARAM(GetWindowLongPtr(hDefaultBtn, GWLP_ID), BN_CLICKED),
                                    (LPARAM)hDefaultBtn);
                                continue;
                            }
                        }
                    }
                    break;
                }
                case VK_ESCAPE: {
                    // Handle Escape key
                    ShowWindow(hwnd, SW_MINIMIZE);
                    continue;
                }
                }
            }
        }

        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return static_cast<int>(msg.wParam);
}

void TrackerWindow::UpdateLabels() {
    std::wstringstream balanceText;
    balanceText << L"Balance: $" << std::fixed << std::setprecision(2) << balance;
    SetWindowText(balanceLabel, balanceText.str().c_str());

    std::wstringstream budgetText;
    budgetText << L"Budget: $" << std::fixed << std::setprecision(2) << budget;
    SetWindowText(budgetLabel, budgetText.str().c_str());

    // Update progress if we have a budget
    if (budget > 0 && progressLabel) {
        double totalExpenses = 0.0;
        for (const auto& tx : transactions) {
            if (tx.type == L"Expense") {
                totalExpenses += tx.amount;
            }
        }
        double progress = (totalExpenses / budget) * 100.0;

        std::wstringstream progressText;
        progressText << L"Budget Progress: " << std::fixed << std::setprecision(1) << progress << L"%";
        SetWindowText(progressLabel, progressText.str().c_str());
    }
}


double TrackerWindow::CalculateMonthlyAverage() {
    if (transactions.empty()) return 0.0;

    std::map<std::wstring, double> monthlyTotals;

    for (const auto& tx : transactions) {
        if (tx.type == L"Expense" && tx.date.length() >= 7) {
            std::wstring month = tx.date.substr(0, 7); // YYYY-MM format
            monthlyTotals[month] += tx.amount;
        }
    }

    if (monthlyTotals.empty()) return 0.0;

    double total = 0.0;
    for (const auto& pair : monthlyTotals) {
        total += pair.second;
    }

    return total / monthlyTotals.size();
}


void TrackerWindow::ShowBudgetProgress() {
    auto categoryTotals = TrackerWindowRenderer::GetCategoryTotals(transactions);

    std::wstringstream report;
    report << L"Budget Progress Report:\n\n";
    report << L"Overall Budget: " << TrackerWindowRenderer::FormatCurrency(budget) << L"\n";

    double totalExpenses = 0.0;
    for (const auto& tx : transactions) {
        if (tx.type == L"Expense") {
            totalExpenses += tx.amount;
        }
    }

    report << L"Total Spent: " << TrackerWindowRenderer::FormatCurrency(totalExpenses) << L"\n";

    if (budget > 0) {
        double spentPercentage = (totalExpenses / budget) * 100;
        report << L"Budget Used: " << std::fixed << std::setprecision(1) << spentPercentage << L"%\n\n";

        if (spentPercentage > 90) {
            report << L"⚠️ WARNING: You've used over 90% of your budget!\n\n";
        }
        else if (spentPercentage > 75) {
            report << L"⚠️ CAUTION: You've used over 75% of your budget.\n\n";
        }
        else {
            report << L"✓ You're within your budget limits.\n\n";
        }
    }

    report << L"Category Breakdown:\n";
    for (const auto& [category, total] : categoryTotals) {
        report << L"  " << category << L": " << TrackerWindowRenderer::FormatCurrency(total) << L"\n";
    }

    double monthlyAvg = CalculateMonthlyAverage();
    if (monthlyAvg > 0) {
        report << L"\nMonthly Average Spending: " << TrackerWindowRenderer::FormatCurrency(monthlyAvg) << L"\n";
    }

    ShowMessage(hwnd, report.str(), L"Budget Progress", MB_OK | WS_TABSTOP);
}

void TrackerWindow::ShowTrendAnalysis() {
    if (transactions.empty()) {
        ShowMessage(hwnd, L"No transaction data available for analysis!", L"Info", MB_OK | WS_TABSTOP);
        return;
    }

    std::map<std::wstring, double> monthlyIncome, monthlyExpenses;

    for (const auto& tx : transactions) {
        std::wstring month = tx.date.empty() || tx.date.length() < 7 ? L"Unknown" : tx.date.substr(0, 7);

        if (tx.type == L"Income") {
            monthlyIncome[month] += tx.amount;
        }
        else {
            monthlyExpenses[month] += tx.amount;
        }
    }

    std::wstringstream analysis;
    analysis << L"📈 Financial Trend Analysis\n\n";

    // Monthly breakdown
    for (const auto& [month, income] : monthlyIncome) {
        double expenses = monthlyExpenses[month];
        double netFlow = income - expenses;

        analysis << L"📅 Month " << month << L":\n";
        analysis << L"  💰 Income: " << TrackerWindowRenderer::FormatCurrency(income) << L"\n";
        analysis << L"  💸 Expenses: " << TrackerWindowRenderer::FormatCurrency(expenses) << L"\n";
        analysis << L"  📊 Net Flow: " << TrackerWindowRenderer::FormatCurrency(netFlow);

        if (netFlow > 0) {
            analysis << L" ✅ (Positive)\n\n";
        }
        else {
            analysis << L" ⚠️ (Deficit)\n\n";
        }
    }

    // Top spending categories
    auto categoryTotals = TrackerWindowRenderer::GetCategoryTotals(transactions);
    if (!categoryTotals.empty()) {
        analysis << L"🏆 Top Spending Categories:\n";

        // Sort categories by amount (descending)
        std::vector<std::pair<std::wstring, double>> sortedCategories(
            categoryTotals.begin(), categoryTotals.end());
        std::sort(sortedCategories.begin(), sortedCategories.end(),
            [](const auto& a, const auto& b) { return a.second > b.second; });

        for (size_t i = 0; i < min(size_t(5), sortedCategories.size()); ++i) {
            analysis << L"  " << (i + 1) << L". " << sortedCategories[i].first
                << L": " << TrackerWindowRenderer::FormatCurrency(sortedCategories[i].second) << L"\n";
        }
    }

    // Use custom trend analysis window instead of MessageBox
    TrackerWindowRenderer::ShowCustomTrendAnalysis(hwnd, analysis.str());
}

// UPDATED ExportToCSV() function - Replace your existing one
void TrackerWindow::ExportToCSV() {
    if (transactions.empty() && categoryBudgets.empty()) {
        ShowMessage(hwnd, L"No transactions or budgets to export!", L"Info", MB_OK);
        return;
    }

    // Create user-specific filename
    std::wstring userFileName = currentUsername + L"_financial_data.csv";

    // Create custom file dialog with user-specific default name
    OPENFILENAME ofn = {};
    wchar_t fileName[MAX_PATH];
    wcscpy_s(fileName, userFileName.c_str());

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"Encrypted CSV Files\0*.csv\0All Files\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrDefExt = L"csv";
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT | OFN_EXPLORER;

    if (GetSaveFileName(&ofn)) {
        // Create CSV content
        std::wstringstream csvContent;

        // Add user header (for verification)
        csvContent << L"USER:" << currentUsername << L"\n";

        // Write transactions section
        csvContent << L"=== TRANSACTIONS ===\n";
        csvContent << L"Date,Type,Category,Amount,Description,Overall_Budget\n";

        for (const auto& tx : transactions) {
            csvContent << tx.date << L"," << tx.type << L"," << tx.category << L","
                << tx.amount << L",\"" << tx.description << L"\"," << budget << L"\n";
        }

        // Write category budgets section
        if (!categoryBudgets.empty()) {
            csvContent << L"\n=== CATEGORY BUDGETS ===\n";
            csvContent << L"Category,Budget_Amount,Spent_Amount,Remaining,Percentage_Used\n";

            for (const auto& [category, goal] : categoryBudgets) {
                double remaining = goal.budgetAmount - goal.spentAmount;
                double percentageUsed = goal.budgetAmount > 0 ? (goal.spentAmount / goal.budgetAmount) * 100 : 0;

                csvContent << category << L","
                    << goal.budgetAmount << L","
                    << goal.spentAmount << L","
                    << remaining << L","
                    << percentageUsed << L"\n";
            }
        }

        // Write summary section
        csvContent << L"\n=== SUMMARY ===\n";
        csvContent << L"Item,Value\n";
        csvContent << L"Current_Balance," << balance << L"\n";
        csvContent << L"Overall_Budget," << budget << L"\n";
        csvContent << L"Total_Transactions," << transactions.size() << L"\n";
        csvContent << L"Category_Budgets_Set," << categoryBudgets.size() << L"\n";

        // Convert to UTF-8 and encrypt
        std::string utf8Content = WideToUtf8(csvContent.str());
        std::string encryptionKey = WideToUtf8(currentPassword + currentUsername); // Use password + username as key
        std::string encryptedContent = EncryptDecryptData(utf8Content, encryptionKey);

        // Write encrypted content to file
        std::ofstream file(fileName, std::ios::binary);
        if (!file.is_open()) {
            ShowMessage(hwnd, L"Failed to create export file!", L"Export Error", MB_ICONERROR);
            return;
        }

        file.write(encryptedContent.c_str(), encryptedContent.size());
        file.close();

        ShowMessage(hwnd, L"Encrypted financial data exported successfully.\nOnly you can open this file with your login credentials.", L"Export Complete");
    }
}

// UPDATED ImportFromCSV() function - Replace your existing one
void TrackerWindow::ImportFromCSV() {
    OPENFILENAME ofn = {};
    wchar_t fileName[MAX_PATH] = L"";

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"Encrypted CSV Files\0*.csv\0All Files\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_EXPLORER;

    if (GetOpenFileName(&ofn)) {
        // Read encrypted file content
        std::ifstream file(fileName, std::ios::binary);
        if (!file.is_open()) {
            ShowMessage(hwnd, L"Failed to open import file!", L"Import Error", MB_ICONERROR);
            return;
        }

        // Read all content
        std::string encryptedContent((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        file.close();

        // Try to decrypt with current user credentials
        std::string encryptionKey = WideToUtf8(currentPassword + currentUsername);
        std::string decryptedContent = EncryptDecryptData(encryptedContent, encryptionKey);

        // Convert back to wide string
        std::wstring content = Utf8ToWide(decryptedContent);

        // Verify if decryption was successful by checking for user header
        if (content.find(L"USER:" + currentUsername) == std::wstring::npos) {
            // Try to prompt for different credentials
            ShowMessage(hwnd, L"This file doesn't belong to the current user or is corrupted.\nMake sure you're logged in with the correct account.", L"Access Denied", MB_ICONWARNING);
            return;
        }

        // Parse the decrypted content
        std::wstringstream ss(content);
        std::wstring line;
        int transactionsImported = 0;
        int budgetsImported = 0;
        bool budgetSet = false;
        bool inTransactions = false;
        bool inBudgets = false;
        bool inSummary = false;

        while (std::getline(ss, line)) {
            // Skip user header line
            if (line.find(L"USER:") != std::wstring::npos) continue;

            // Check for section headers
            if (line.find(L"=== TRANSACTIONS ===") != std::wstring::npos) {
                inTransactions = true;
                inBudgets = false;
                inSummary = false;
                continue;
            }
            else if (line.find(L"=== CATEGORY BUDGETS ===") != std::wstring::npos) {
                inTransactions = false;
                inBudgets = true;
                inSummary = false;
                continue;
            }
            else if (line.find(L"=== SUMMARY ===") != std::wstring::npos) {
                inTransactions = false;
                inBudgets = false;
                inSummary = true;
                continue;
            }

            // Skip empty lines and headers
            if (line.empty() || line.find(L"Date,Type,Category") != std::wstring::npos ||
                line.find(L"Category,Budget_Amount") != std::wstring::npos ||
                line.find(L"Item,Value") != std::wstring::npos) {
                continue;
            }

            // Parse transactions
            if (inTransactions) {
                std::vector<std::wstring> fields;
                std::wstringstream lineStream(line);
                std::wstring field;

                while (std::getline(lineStream, field, L',')) {
                    // Remove quotes if present
                    if (!field.empty() && field.front() == L'"' && field.back() == L'"') {
                        field = field.substr(1, field.length() - 2);
                    }
                    fields.push_back(field);
                }

                if (fields.size() >= 5) {
                    Transaction tx;
                    tx.date = fields[0];
                    tx.type = fields[1];
                    tx.category = fields[2];
                    tx.amount = std::wcstof(fields[3].c_str(), nullptr);
                    tx.description = fields[4];

                    transactions.push_back(tx);

                    // Update balance
                    if (tx.type == L"Income") {
                        balance += tx.amount;
                    }
                    else {
                        balance -= tx.amount;
                    }
                    transactionsImported++;

                    // Import overall budget from first row if available
                    if (fields.size() > 5 && !budgetSet) {
                        budget = std::wcstof(fields[5].c_str(), nullptr);
                        budgetSet = true;
                    }
                }
            }
            // Parse category budgets
            else if (inBudgets) {
                std::vector<std::wstring> fields;
                std::wstringstream lineStream(line);
                std::wstring field;

                while (std::getline(lineStream, field, L',')) {
                    fields.push_back(field);
                }

                if (fields.size() >= 3) {
                    BudgetGoal goal;
                    goal.category = fields[0];
                    goal.budgetAmount = std::wcstof(fields[1].c_str(), nullptr);
                    goal.spentAmount = std::wcstof(fields[2].c_str(), nullptr);

                    categoryBudgets[fields[0]] = goal;
                    budgetsImported++;
                }
            }
            // Parse summary (optional, for overall budget if not in transactions)
            else if (inSummary) {
                if (line.find(L"Overall_Budget,") != std::wstring::npos && !budgetSet) {
                    size_t commaPos = line.find(L',');
                    if (commaPos != std::wstring::npos) {
                        budget = std::wcstof(line.substr(commaPos + 1).c_str(), nullptr);
                        budgetSet = true;
                    }
                }
            }
        }

        UpdateLabels();

        wchar_t msg[256];
        swprintf_s(msg, L"Import completed successfully!\nTransactions: %d\nCategory Budgets: %d\nOverall Budget: %s",
            transactionsImported, budgetsImported, budgetSet ? L"Yes" : L"No");
        ShowMessage(hwnd, msg, L"Import Complete");
    }
}


void TrackerWindow::SetCategoryBudget() {
    // Create modal dialog for category budget input
    CategoryBudgetData dialogData = { L"", 0.0, false };

    // Register dialog class if needed
    static bool registered = false;
    if (!registered) {
        WNDCLASS wc = {};
        wc.lpfnWndProc = TrackerWindowRenderer::CategoryBudgetDialogProc;
        wc.hInstance = GetModuleHandle(nullptr);
        wc.lpszClassName = L"CategoryBudgetDialog";
        wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClass(&wc);
        registered = true;
    }

    // Create modal dialog
    HWND hDialog = CreateWindowEx(
        WS_EX_DLGMODALFRAME | WS_EX_TOPMOST,
        L"CategoryBudgetDialog",
        L"Set Category Budget",
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, 400, 250,
        hwnd, nullptr, GetModuleHandle(nullptr), &dialogData
    );

    if (!hDialog) {
        ShowMessage(hwnd, L"Failed to create budget dialog!", L"Error", MB_ICONERROR | WS_TABSTOP);
        return;
    }

    // Enable the dialog and disable parent
    EnableWindow(hwnd, FALSE);
    ShowWindow(hDialog, SW_SHOW);
    SetFocus(hDialog);

    // FIXED: Proper message loop for modal dialog
    MSG msg;
    bool dialogActive = true;

    while (dialogActive && GetMessage(&msg, nullptr, 0, 0)) {
        // Check if dialog window still exists
        if (!IsWindow(hDialog)) {
            dialogActive = false;
            break;
        }

        // Handle dialog-specific messages
        if (msg.hwnd == hDialog || IsChild(hDialog, msg.hwnd)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);

            // Check if WM_QUIT was posted from dialog
            if (msg.message == WM_QUIT) {
                dialogActive = false;
                // Put the quit message back for the main message loop
                PostQuitMessage((int)msg.wParam);
                break;
            }
        }
        else {
            // Handle other windows' messages normally
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    // Re-enable parent window
    EnableWindow(hwnd, TRUE);
    SetForegroundWindow(hwnd);

    // Process result if confirmed
    if (dialogData.confirmed && !dialogData.category.empty() && dialogData.amount > 0) {
        BudgetGoal goal;
        goal.category = dialogData.category;
        goal.budgetAmount = dialogData.amount;
        goal.spentAmount = 0.0;

        // Calculate current spending for this category
        for (const auto& tx : transactions) {
            if (tx.type == L"Expense" && tx.category == dialogData.category) {
                goal.spentAmount += tx.amount;
            }
        }

        categoryBudgets[dialogData.category] = goal;

        wchar_t msg[256];
        swprintf_s(msg, L"Budget set for '%s': $%.2f\nCurrent spent: $%.2f (%.1f%%)",
            dialogData.category.c_str(),
            dialogData.amount,
            goal.spentAmount,
            goal.budgetAmount > 0 ? (goal.spentAmount / goal.budgetAmount) * 100 : 0);

        ShowMessage(hwnd, msg, L"Budget Set Successfully", WS_TABSTOP);
    }
}


void TrackerWindow::ShowBudgetAlert() {
    if (categoryBudgets.empty()) return;

    std::wstringstream alerts;
    bool hasAlerts = false;

    alerts << L"🎯 Category Budget Status:\n\n";

    for (const auto& [category, goal] : categoryBudgets) {
        if (goal.budgetAmount > 0) {
            double percentage = (goal.spentAmount / goal.budgetAmount) * 100;

            alerts << L"📂 " << category << L":\n";
            alerts << L"   Budget: $" << std::fixed << std::setprecision(2) << goal.budgetAmount << L"\n";
            alerts << L"   Spent: $" << goal.spentAmount << L" (" << std::setprecision(1) << percentage << L"%)\n";

            if (percentage >= 100) {
                alerts << L"   ❌ OVER BUDGET!\n\n";
                hasAlerts = true;
            }
            else if (percentage >= 90) {
                alerts << L"   ⚠️ Near limit (90%+)\n\n";
                hasAlerts = true;
            }
            else if (percentage >= 75) {
                alerts << L"   ⚠️ High usage (75%+)\n\n";
                hasAlerts = true;
            }
            else {
                alerts << L"   ✅ Within budget\n\n";
            }
        }
    }

    if (hasAlerts || !categoryBudgets.empty()) {
        ShowMessage(hwnd, alerts.str(), hasAlerts ? L"Budget Alert" : L"Budget Status",
            hasAlerts ? MB_ICONWARNING : MB_ICONINFORMATION | WS_TABSTOP);
    }
}

void TrackerWindow::StartBalanceAnimation() {
    if (animationTimer != 0) {
        KillTimer(hwnd, animationTimer);
    }

    animatedBalance = balance; // Start from current balance for smooth animation
    animationActive = true;
    animationTimer = SetTimer(hwnd, TIMER_ANIMATION, 100, nullptr); // 20 FPS
}

void TrackerWindow::UpdateAnimation() {
    if (!animationActive) return;

    const double animationSpeed = 0.1;
    double difference = balance - animatedBalance;

    if (abs(difference) < 0.01) {
        animatedBalance = balance;
        animationActive = false;
        if (animationTimer != 0) {
            KillTimer(hwnd, animationTimer);
            animationTimer = 0;
        }
    }
    else {
        animatedBalance += difference * animationSpeed;
    }

    // Update the display
    std::wstringstream balanceText;
    balanceText << L"Balance: $" << std::fixed << std::setprecision(2) << animatedBalance;
    SetWindowText(balanceLabel, balanceText.str().c_str());
}

// Window procedure implementations



LRESULT CALLBACK TrackerWindow::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    TrackerWindow* pThis = nullptr;

    if (uMsg == WM_NCCREATE) {
        CREATESTRUCT* pCreate = reinterpret_cast<CREATESTRUCT*>(lParam);
        pThis = static_cast<TrackerWindow*>(pCreate->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
        pThis->hwnd = hwnd;
    }
    else {
        pThis = reinterpret_cast<TrackerWindow*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
    }

    if (pThis) {
        return pThis->HandleMessage(uMsg, wParam, lParam);
    }
    else {
        return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
}

LRESULT TrackerWindow::HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {

    case WM_CREATE: {
        SetTimer(this->hwnd, 1, 100, NULL); // 20 fps
        HICON hIcon = (HICON)LoadImage(GetModuleHandle(NULL),
            MAKEINTRESOURCE(IDI_APP_ICON),
            IMAGE_ICON,
            32, 32,
            LR_DEFAULTCOLOR);
        SendMessage(hwnd, WM_SETICON, ICON_BIG, (LPARAM)hIcon);

        // Small icon for taskbar
        HICON hIconSmall = (HICON)LoadImage(GetModuleHandle(NULL),
            MAKEINTRESOURCE(IDI_APP_ICON),
            IMAGE_ICON,
            16, 16,
            LR_DEFAULTCOLOR);
        SendMessage(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)hIconSmall);

        hBackground = CreateSolidBrush(RGB(0, 0, 0));

        CreateWindow(L"STATIC", L"Amount:", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            20, 20, 100, 20, hwnd, nullptr, nullptr, nullptr);
        // Enhanced input controls with better positioning
        inputAmount = CreateWindow(L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP,  // ← Regular edit control
            20, 45, 120, 30, hwnd, (HMENU)IDC_INPUT_AMOUNT, nullptr, nullptr);

        // Add description input
        inputDescription = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP,
            20, 100, 200, 30, hwnd, (HMENU)IDC_INPUT_DESCRIPTION, nullptr, nullptr);

        // Create static label for description
        CreateWindow(L"STATIC", L"Description:", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            20, 80, 100, 20, hwnd, nullptr, nullptr, nullptr);

        // Enhanced category combo with more categories
        categoryCombo = CreateWindow(L"COMBOBOX", nullptr,
            CBS_DROPDOWN | WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_AUTOHSCROLL | WS_TABSTOP,
            160, 50, 140, 200, hwnd, (HMENU)1080, nullptr, nullptr);

        // Add comprehensive default categories
        {
            const wchar_t* categories[] = {
                L"Groceries", L"Mortgage/Rent", L"Utilities", L"Phone/Internet",
                L"Transportation", L"Healthcare", L"Entertainment", L"Dining Out",
                L"Clothing", L"Insurance", L"Debt Payment", L"Education",
                L"Home Improvement", L"Travel", L"Gifts", L"Personal Care",
                L"Savings", L"Investment", L"Emergency Fund", L"Other"
            };

            for (const auto& category : categories) {
                SendMessage(categoryCombo, CB_ADDSTRING, 0, (LPARAM)category);
            }
            SendMessage(categoryCombo, CB_SETCURSEL, 0, 0);
        }

        // Enhanced action buttons with better styling
        CreateWindowW(L"BUTTON", L"Logout",
            WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON | WS_TABSTOP,
            20, 385, 100, 30, // Adjust X/Y to fit your layout
            hwnd, (HMENU)ID_LOGOUT_BUTTON, (HINSTANCE)GetWindowLongPtr(hwnd, GWLP_HINSTANCE), NULL);

        CreateWindow(L"BUTTON", L"💰 Add Income", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
            320, 45, 120, 35, hwnd, (HMENU)IDC_ADD_INCOME, nullptr, nullptr);


        CreateWindow(L"BUTTON", L"💸 Add Expense", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP,
            450, 45, 120, 35, hwnd, (HMENU)IDC_ADD_EXPENSE, nullptr, nullptr);


        // Budget section
        CreateWindow(L"STATIC", L"Monthly Budget:", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            20, 130, 120, 20, hwnd, nullptr, nullptr, nullptr);

        inputBudget = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER | WS_TABSTOP,
            20, 155, 120, 30, hwnd, (HMENU)IDC_INPUT_BUDGET, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"Set Budget", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            150, 155, 100, 30, hwnd, (HMENU)IDC_SET_BUDGET, nullptr, nullptr);

        // File operations section
        CreateWindow(L"BUTTON", L"💾 Save", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            270, 155, 80, 30, hwnd, (HMENU)IDC_SAVE, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"📂 Load", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            360, 155, 80, 30, hwnd, (HMENU)IDC_LOAD, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"🔄 Reset", WS_CHILD | WS_VISIBLE| WS_TABSTOP,
            450, 155, 80, 30, hwnd, (HMENU)IDC_RESET_DATA, nullptr, nullptr);

        // Advanced features section
        CreateWindow(L"STATIC", L"📊 Reports & Analysis:", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            20, 190, 200, 20, hwnd, nullptr, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"📋 Summary", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            20, 215, 100, 30, hwnd, (HMENU)IDC_SUMMARY, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"📊 Bar Chart", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            130, 215, 100, 30, hwnd, (HMENU)IDC_GRAPH, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"🥧 Pie Chart", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            240, 215, 100, 30, hwnd, (HMENU)IDC_PIE_CHART, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"📝 History", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            350, 215, 100, 30, hwnd, (HMENU)IDC_HISTORY, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"🎯 Budget Progress", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            460, 215, 120, 30, hwnd, (HMENU)IDC_BUDGET_PROGRESS, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"📈 Trends", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            20, 285, 100, 30, hwnd, (HMENU)IDC_TREND_ANALYSIS, nullptr, nullptr);

        // Import/Export section
        CreateWindow(L"STATIC", L"💾 Data Management:", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            350, 190, 200, 20, hwnd, nullptr, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"📤 Export CSV", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            130, 250, 100, 30, hwnd, (HMENU)IDC_EXPORT_CSV, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"📥 Import CSV", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            240, 250, 100, 30, hwnd, (HMENU)IDC_IMPORT_CSV, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"🔄 Update CSV", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            20, 250, 100, 30, hwnd, (HMENU)IDC_UPDATE_CSV, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"🎯 Category Budget", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            350, 250, 130, 30, hwnd, (HMENU)IDC_SET_CATEGORY_BUDGET, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"🔍 Show Path", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            490, 250, 100, 30, hwnd, (HMENU)IDC_DEBUG_PATH, nullptr, nullptr);

        // AI & Advanced Features Row (Bottom Row - Three Buttons Centered)
        CreateWindow(L"BUTTON", L"🤖 AI Assistant", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            140, 285, 130, 30, hwnd, (HMENU)IDC_AI_ASSISTANT, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"🤖 AI Summary", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            280, 285, 130, 30, hwnd, (HMENU)IDC_AI_SUMMARY, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"📊 View Budgets", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            420, 285, 130, 30, hwnd, (HMENU)IDC_VIEW_CATEGORY_BUDGETS, nullptr, nullptr);

        // Enhanced display labels with better positioning
        balanceLabel = CreateWindow(L"STATIC", L"Balance: $0.00", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            20, 320, 300, 30, hwnd, nullptr, nullptr, nullptr);

        budgetLabel = CreateWindow(L"STATIC", L"Budget: $0.00", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            20, 350, 300, 30, hwnd, nullptr, nullptr, nullptr);

        // Progress indicator
        progressLabel = CreateWindow(L"STATIC", L"Budget Progress: 0%", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            350, 320, 250, 30, hwnd, nullptr, nullptr, nullptr);
        // Load existing data
        SetTabOrder();
        LoadData();

        // Start periodic budget checking
        SetTimer(hwnd, TIMER_BUDGET_CHECK, 60000, nullptr); // Check every minute

        break;
    }
    case WM_TIMER: {
        RECT clientRect;
        GetClientRect(this->hwnd, &clientRect);

        // Repaint the entire window, no background erase (less flicker)
        InvalidateRect(this->hwnd, &clientRect, FALSE);
        return 0;
    }
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT* dis = (DRAWITEMSTRUCT*)lParam;
        if (dis->CtlType == ODT_COMBOBOX && dis->CtlID == 1080) {
            HDC hdc = dis->hDC;
            RECT rect = dis->rcItem;

            // Background
            HBRUSH bgBrush = CreateSolidBrush(RGB(0, 0, 0));
            FillRect(hdc, &rect, bgBrush);
            DeleteObject(bgBrush);

            // Text
            SetTextColor(hdc, RGB(0, 255, 255));
            SetBkMode(hdc, TRANSPARENT);

            if (dis->itemID != (UINT)-1) {
                wchar_t text[256];
                SendMessage(categoryCombo, CB_GETLBTEXT, dis->itemID, (LPARAM)text);
                DrawText(hdc, text, -1, &rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            }

            // Selection highlighting
            if (dis->itemState & ODS_SELECTED) {
                HPEN pen = CreatePen(PS_SOLID, 1, RGB(0, 255, 255));
                HPEN oldPen = (HPEN)SelectObject(hdc, pen);
                Rectangle(hdc, rect.left, rect.top, rect.right, rect.bottom);
                SelectObject(hdc, oldPen);
                DeleteObject(pen);
            }
            return TRUE;
        }
        break;
    }

    case WM_MEASUREITEM: {
        MEASUREITEMSTRUCT* mis = (MEASUREITEMSTRUCT*)lParam;
        if (mis->CtlType == ODT_COMBOBOX && mis->CtlID == 1080) {
            mis->itemHeight = 20;
            return TRUE;
        }
        break;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(this->hwnd, &ps);

        SetBkMode(hdc, TRANSPARENT);

        RECT clientRect;
        GetClientRect(this->hwnd, &clientRect);

        const int width = clientRect.right - clientRect.left;
        const int height = clientRect.bottom - clientRect.top;

        // GDI+ offscreen buffer
        Graphics screenGraphics(hdc);
        Bitmap buffer(width, height, &screenGraphics);
        Graphics g(&buffer);

        // Use the full client rect
        TrackerWindowRenderer::DrawFinancialGraphics(g, clientRect);

        // Blit buffer to screen (full size)
        screenGraphics.DrawImage(&buffer, 0, 0, width, height);

        EndPaint(this->hwnd, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1; // We fully paint via WM_PAINT; prevents extra clearing/flicker.


    case WM_COMMAND: {
        switch (LOWORD(wParam)) {
        case IDC_ADD_INCOME: {
            wchar_t buf[128], descBuf[256];
            GetWindowText(inputAmount, buf, 128);
            GetWindowText(inputDescription, descBuf, 256);
            double value = _wtof(buf);

            if (value <= 0) {
                ShowMessage(hwnd, L"Please enter a valid amount!", L"Input Error", MB_ICONWARNING | WS_TABSTOP);
                break;
            }

            wchar_t categoryBuf[128] = L"";
            int sel = (int)SendMessage(categoryCombo, CB_GETCURSEL, 0, 0);
            if (sel >= 0) {
                SendMessage(categoryCombo, CB_GETLBTEXT, sel, (LPARAM)categoryBuf);
            }

            Transaction tx;
            tx.type = L"Income";
            tx.amount = value;
            tx.category = categoryBuf;
            tx.date = TrackerWindowRenderer::GetCurrentDate();
            tx.description = descBuf;

            transactions.push_back(tx);
            balance += tx.amount;

            SetWindowText(inputAmount, L"");
            SetWindowText(inputDescription, L"");

            StartBalanceAnimation();
            UpdateLabels();
            break;
        }
        case ID_LOGOUT_BUTTON: {
            int choice = MessageBox(hwnd, L"Are you sure you want to log out?", L"Confirm Logout", MB_YESNO | MB_ICONQUESTION);
            if (choice == IDYES) {
                // Optional: delete saved login data
                // DeleteFileW(LoginDialog::GetUserDataPath().c_str());

                // Clear in-memory username/password
                currentUsername.clear();
                currentPassword.clear();

                // Hide tracker window
                ShowWindow(hwnd, SW_HIDE);

                // Show login dialog again
                std::wstring username;
                std::wstring password;
                if (LoginDialog::Show(NULL, username, password)) {
                    currentUsername = username;
                    currentPassword = password;
                    ShowWindow(hwnd, SW_SHOW);
                }
                else {
                    PostQuitMessage(0);
                }
            }
            break;
        }
        case IDC_AI_ASSISTANT: {
            std::wstring tip = FetchOnlineFinancialTip();
            std::wstring full = L"💬 AI Financial Assistant\n\n" + tip;
            TrackerWindowRenderer::ShowCustomAIDialog(hwnd, full, L"🤖 AI Financial Assistant");
            break;
        }
        case IDC_AI_SUMMARY: {
            std::wstring aiSummary = GenerateFinancialSummary(balance, budget, transactions);
            TrackerWindowRenderer::ShowCustomAIDialog(hwnd, aiSummary, L"🤖 AI Financial Analysis");
            break;
        }
        case IDC_VIEW_CATEGORY_BUDGETS:
            TrackerWindowRenderer::ShowCategoryBudgetsDetailed(hwnd, this);
            break;

        case IDC_ADD_EXPENSE: {
            wchar_t buf[128], descBuf[256];
            GetWindowText(inputAmount, buf, 128);
            bool valid = true;
            bool hasDecimal = false;
            for (int i = 0; buf[i] != L'\0'; i++) {
                if (buf[i] == L'.') {
                    if (hasDecimal) {  // Only one decimal allowed
                        valid = false;
                        break;
                    }
                    hasDecimal = true;
                }
                else if (!iswdigit(buf[i])) {
                    valid = false;
                    break;
                }
            }

            if (!valid || wcslen(buf) == 0) {
                ShowMessage(hwnd, L"Please enter a valid amount (e.g., 12.99)", L"Input Error", MB_ICONWARNING | WS_TABSTOP);
                SetFocus(inputAmount);
                break;
            }


            GetWindowText(inputDescription, descBuf, 256);
            double value = _wtof(buf);

            if (value <= 0) {
                ShowMessage(hwnd, L"Please enter a valid amount!", L"Input Error", MB_ICONWARNING | WS_TABSTOP);
                break;
            }

            wchar_t categoryBuf[128] = L"";
            int sel = (int)SendMessage(categoryCombo, CB_GETCURSEL, 0, 0);
            if (sel >= 0) {
                SendMessage(categoryCombo, CB_GETLBTEXT, sel, (LPARAM)categoryBuf);
            }

            Transaction tx;
            tx.type = L"Expense";
            tx.amount = value;
            tx.category = categoryBuf;
            tx.date = TrackerWindowRenderer::GetCurrentDate();
            tx.description = descBuf;

            transactions.push_back(tx);
            balance -= tx.amount;

            // FIXED: Update category budget spent amount when expense is added
            if (categoryBudgets.find(tx.category) != categoryBudgets.end()) {
                categoryBudgets[tx.category].spentAmount += tx.amount;
            }

            // Clear input fields
            SetWindowText(inputAmount, L"");
            SetWindowText(inputDescription, L"");

            StartBalanceAnimation();
            ShowBudgetAlert();
            UpdateLabels();
            break;
        
        }

        case IDC_SET_BUDGET: {
            wchar_t buf[128];
            GetWindowText(inputBudget, buf, 128);
            budget = _wtof(buf);
            UpdateLabels();
            break;
        }

        case IDC_GRAPH: {
            TrackerWindowRenderer::ShowSpendingGraph(hwnd, transactions);
            break;
        }

        case IDC_SUMMARY: {
            double totalIncome = 0.0, totalExpense = 0.0;
            std::map<std::wstring, double> categoryTotals;

            for (const auto& tx : transactions) {
                if (tx.type == L"Income")
                    totalIncome += tx.amount;
                else {
                    totalExpense += tx.amount;
                    categoryTotals[tx.category] += tx.amount;
                }
            }

            std::wstringstream report;
            report << L"Summary Report:\n\n"
                << L"Total Income: $" << std::fixed << std::setprecision(2) << totalIncome << L"\n"
                << L"Total Expenses: $" << totalExpense << L"\n"
                << L"Balance: $" << (totalIncome - totalExpense) << L"\n\n"
                << L"Spending by Category:\n";

            for (const auto& [category, total] : categoryTotals) {
                report << L"  " << category << L": $" << total << L"\n";
            }

            // Use custom summary window instead of MessageBox
            TrackerWindowRenderer::ShowCustomSummary(hwnd, report.str());
            break;
        }

        case IDC_SAVE:
            SaveData();
            break;

        case IDC_LOAD:
            LoadData();
            break;

        case IDC_RESET_DATA:
            ResetData();
            break;

        case IDC_DEBUG_PATH: {
            std::wstring msg = L"Data storage location:\n" + dataFilePath;
            ShowMessage(hwnd, msg, L"Debug Info" , WS_TABSTOP);
            break;
        }

        case IDC_PIE_CHART:
            TrackerWindowRenderer::ShowPieChart(hwnd, TrackerWindowRenderer::GetCategoryTotals(transactions));
            break;

        case IDC_HISTORY:
            TrackerWindowRenderer::ShowTransactionHistory(hwnd, transactions);
            break;


        case IDC_BUDGET_PROGRESS:
            ShowBudgetProgress();
            break;

        case IDC_TREND_ANALYSIS:
            ShowTrendAnalysis();
            break;

        case IDC_EXPORT_CSV:
            ExportToCSV();
            break;

        case IDC_IMPORT_CSV:
            ImportFromCSV();
            break;

        case IDC_UPDATE_CSV: {
            if (transactions.empty()) {
                ShowMessage(hwnd, L"No transactions to update!", L"Info", MB_OK | WS_TABSTOP);
                break;
            }

            OPENFILENAME ofn = {};
            wchar_t fileName[MAX_PATH] = L"";

            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFile = fileName;
            ofn.nMaxFile = MAX_PATH;
            ofn.lpstrFilter = L"CSV Files\0*.csv\0All Files\0*.*\0";
            ofn.nFilterIndex = 1;
            ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

            if (GetOpenFileName(&ofn)) {
                std::wofstream file(fileName, std::ios::out | std::ios::trunc);
                if (!file.is_open()) {
                    ShowMessage(hwnd, L"Failed to open file for updating!", L"Update Error", MB_ICONERROR | WS_TABSTOP);
                    break;
                }

                // Write CSV header
                file << L"Date,Type,Category,Amount,Description,Budget\n";

                // Write transactions
                for (const auto& tx : transactions) {
                    file << tx.date << L"," << tx.type << L"," << tx.category << L","
                        << tx.amount << L",\"" << tx.description << L"\"," << budget << L"\n";
                }

                file.close();
                ShowMessage(hwnd, L"CSV file updated successfully!", L"Update Complete", WS_TABSTOP);
            }
            break;
        }

        case IDC_SET_CATEGORY_BUDGET:
            SetCategoryBudget();
            break;
        }
        break;
    }

    case WM_KEYDOWN: {
        if (wParam == VK_RETURN && GetFocus() == categoryCombo) {
            // Get current text when Enter is pressed
            wchar_t buffer[256];
            GetWindowText(categoryCombo, buffer, 256);

            // Add to combobox items if not empty and not already exists
            if (buffer[0] != '\0' && SendMessage(categoryCombo, CB_FINDSTRINGEXACT, -1, (LPARAM)buffer) == CB_ERR) {
                SendMessage(categoryCombo, CB_ADDSTRING, 0, (LPARAM)buffer);
            }
            SetWindowText(categoryCombo, L""); // Clear for next entry
            return 0;
        }
        break;
    }

    case WM_CTLCOLORLISTBOX: {
        // Handle the dropdown list background and text color
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, RGB(0, 255, 255));  // Cyan text
        SetBkColor(hdc, RGB(0, 0, 0));        // Black background
        return (LRESULT)GetStockObject(BLACK_BRUSH);
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdcStatic = (HDC)wParam;
        HWND hwndStatic = (HWND)lParam;

        // Check if it's one of our labels
        if (hwndStatic == balanceLabel || hwndStatic == budgetLabel || hwndStatic == progressLabel) {
            SetTextColor(hdcStatic, RGB(0, 255, 255)); // Nice cyan color
            SetBkColor(hdcStatic, RGB(0, 0, 0));       // Black background
            SetBkMode(hdcStatic, OPAQUE);              // Ensure background is drawn
            return (LRESULT)hBlackBrush;
        }
        // Default handling for other static controls
        SetTextColor(hdcStatic, RGB(0, 255, 255));    // Existing cyan
        SetBkMode(hdcStatic, TRANSPARENT);
        return (INT_PTR)hBackground;
    }
    case WM_CTLCOLOREDIT:
    {
        if ((HWND)lParam == GetWindow(categoryCombo, GW_CHILD)) // Combobox's edit control
        {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, RGB(0, 255, 255)); // Cyan color
            SetBkColor(hdc, RGB(0, 0, 0));       // Black background
            return (LRESULT)GetStockObject(BLACK_BRUSH);
        }
        // Fall through to existing handler
        break;
    }
    case WM_CTLCOLORBTN:
    {
        HDC hdcStatic = (HDC)wParam;
        SetBkMode(hdcStatic, RGB(0, 0, 0));
        SetTextColor(hdcStatic, RGB(0, 255, 255)); // Cyan text
        // Return existing background brush (hBackground)
        return (INT_PTR)hBackground;
    }

    case WM_DESTROY:
        DeleteObject(hBlackBrush);
        DeleteObject(hBackground);
        PostQuitMessage(0);
        break;
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);

}