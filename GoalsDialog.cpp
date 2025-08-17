#include <windows.h>
#include <string>
#include <vector>
#include "TrackerWindow.h"
#include <map>
#include <gdiplus.h>
#include "resource.h"
#include "InputBox.h"

// Goals and Savings Tracker
struct SavingsGoal {
    std::wstring name;
    double targetAmount;
    double currentAmount;
    std::wstring deadline;
    std::wstring description;
};

class GoalsDialog {
private:
    HWND hwnd;
    std::vector<SavingsGoal> goals;

public:
    static INT_PTR CALLBACK DialogProc(HWND hwndDlg, UINT msg, WPARAM wParam, LPARAM lParam);
    void AddGoal(const SavingsGoal& goal);
    void UpdateGoal(int index, double amount);
    void DisplayGoals(HWND listHwnd);
    void DrawGoalsProgress(HDC hdc, const RECT& rect);
};

INT_PTR CALLBACK GoalsDialog::DialogProc(HWND hwndDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    static GoalsDialog* pThis = nullptr;

    switch (msg) {
    case WM_INITDIALOG: {
        pThis = (GoalsDialog*)lParam;
        pThis->hwnd = hwndDlg;

        // Initialize dialog controls
        SetWindowText(hwndDlg, L"💰 Financial Goals & Savings Tracker");

        // Create goals list
        HWND listHwnd = CreateWindow(L"LISTBOX", nullptr,
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_BORDER | LBS_NOTIFY,
            20, 20, 400, 200, hwndDlg, (HMENU)1001, nullptr, nullptr);

        // Create input controls
        CreateWindow(L"STATIC", L"Goal Name:", WS_CHILD | WS_VISIBLE,
            20, 240, 80, 20, hwndDlg, nullptr, nullptr, nullptr);

        CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER,
            20, 260, 150, 25, hwndDlg, (HMENU)1002, nullptr, nullptr);

        CreateWindow(L"STATIC", L"Target Amount:", WS_CHILD | WS_VISIBLE,
            180, 240, 100, 20, hwndDlg, nullptr, nullptr, nullptr);

        CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER,
            180, 260, 100, 25, hwndDlg, (HMENU)1003, nullptr, nullptr);

        CreateWindow(L"STATIC", L"Deadline:", WS_CHILD | WS_VISIBLE,
            290, 240, 80, 20, hwndDlg, nullptr, nullptr, nullptr);

        CreateWindow(L"EDIT", L"YYYY-MM-DD", WS_CHILD | WS_VISIBLE | WS_BORDER,
            290, 260, 100, 25, hwndDlg, (HMENU)1004, nullptr, nullptr);

        CreateWindow(L"STATIC", L"Description:", WS_CHILD | WS_VISIBLE,
            20, 295, 80, 20, hwndDlg, nullptr, nullptr, nullptr);

        CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE,
            20, 315, 370, 60, hwndDlg, (HMENU)1005, nullptr, nullptr);

        // Action buttons
        CreateWindow(L"BUTTON", L"Add Goal", WS_CHILD | WS_VISIBLE,
            20, 385, 80, 30, hwndDlg, (HMENU)1006, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"Update Progress", WS_CHILD | WS_VISIBLE,
            110, 385, 120, 30, hwndDlg, (HMENU)1007, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"Delete Goal", WS_CHILD | WS_VISIBLE,
            240, 385, 80, 30, hwndDlg, (HMENU)1008, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"Close", WS_CHILD | WS_VISIBLE,
            330, 385, 60, 30, hwndDlg, (HMENU)IDCLOSE, nullptr, nullptr);

        // Progress display area
        CreateWindow(L"STATIC", L"Goal Progress:", WS_CHILD | WS_VISIBLE,
            440, 20, 120, 20, hwndDlg, nullptr, nullptr, nullptr);

        pThis->DisplayGoals(listHwnd);
        return TRUE;
    }

    case WM_PAINT: {
        if (!pThis) break;

        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwndDlg, &ps);

        RECT progressRect = { 440, 40, 640, 300 };
        pThis->DrawGoalsProgress(hdc, progressRect);

        EndPaint(hwndDlg, &ps);
        return 0;
    }

    case WM_COMMAND:
        if (!pThis) break;

        switch (LOWORD(wParam)) {
        case 1006: { // Add Goal
            wchar_t name[128], target[32], deadline[32], desc[256];

            GetDlgItemText(hwndDlg, 1002, name, 128);
            GetDlgItemText(hwndDlg, 1003, target, 32);
            GetDlgItemText(hwndDlg, 1004, deadline, 32);
            GetDlgItemText(hwndDlg, 1005, desc, 256);

            if (wcslen(name) > 0 && wcslen(target) > 0) {
                SavingsGoal goal;
                goal.name = name;
                goal.targetAmount = _wtof(target);
                goal.currentAmount = 0.0;
                goal.deadline = deadline;
                goal.description = desc;

                pThis->AddGoal(goal);
                pThis->DisplayGoals(GetDlgItem(hwndDlg, 1001));

                // Clear input fields
                SetDlgItemText(hwndDlg, 1002, L"");
                SetDlgItemText(hwndDlg, 1003, L"");
                SetDlgItemText(hwndDlg, 1004, L"");
                SetDlgItemText(hwndDlg, 1005, L"");

                InvalidateRect(hwndDlg, nullptr, TRUE);
            }
            break;
        }

        case 1007: { // Update Progress
            HWND listHwnd = GetDlgItem(hwndDlg, 1001);
            int sel = (int)SendMessage(listHwnd, LB_GETCURSEL, 0, 0);

            if (sel >= 0 && sel < pThis->goals.size()) {
                wchar_t input[64];
                /*if (InputBox(hwndDlg, L"Update Progress",
                    L"Enter amount to add to this goal:", input, 64)) {
                    double amount = _wtof(input);
                    if (amount > 0) {
                        pThis->UpdateGoal(sel, amount);
                        pThis->DisplayGoals(listHwnd);
                        InvalidateRect(hwndDlg, nullptr, TRUE);
                    }
                }*/
            }
            break;
        }

        case 1008: { // Delete Goal
            HWND listHwnd = GetDlgItem(hwndDlg, 1001);
            int sel = (int)SendMessage(listHwnd, LB_GETCURSEL, 0, 0);

            if (sel >= 0 && sel < pThis->goals.size()) {
                if (MessageBox(hwndDlg, L"Delete this goal?", L"Confirm",
                    MB_YESNO | MB_ICONQUESTION) == IDYES) {
                    pThis->goals.erase(pThis->goals.begin() + sel);
                    pThis->DisplayGoals(listHwnd);
                    InvalidateRect(hwndDlg, nullptr, TRUE);
                }
            }
            break;
        }

        case IDCLOSE:
            EndDialog(hwndDlg, 0);
            break;
        }
        return TRUE;

    case WM_CLOSE:
        EndDialog(hwndDlg, 0);
        return TRUE;
    }

    return FALSE;
}

void GoalsDialog::AddGoal(const SavingsGoal& goal) {
    goals.push_back(goal);
}

void GoalsDialog::UpdateGoal(int index, double amount) {
    if (index >= 0 && index < goals.size()) {
        goals[index].currentAmount += amount;
        if (goals[index].currentAmount > goals[index].targetAmount) {
            goals[index].currentAmount = goals[index].targetAmount;
        }
    }
}

void GoalsDialog::DisplayGoals(HWND listHwnd) {
    SendMessage(listHwnd, LB_RESETCONTENT, 0, 0);

    for (const auto& goal : goals) {
        double percentage = (goal.currentAmount / goal.targetAmount) * 100;

        wchar_t listItem[256];
        swprintf_s(listItem, L"%s - $%.2f / $%.2f (%.1f%%)",
            goal.name.c_str(), goal.currentAmount, goal.targetAmount, percentage);

        SendMessage(listHwnd, LB_ADDSTRING, 0, (LPARAM)listItem);
    }
}

void GoalsDialog::DrawGoalsProgress(HDC hdc, const RECT& rect) {
    using namespace Gdiplus;

    Graphics g(hdc);
    g.SetSmoothingMode(SmoothingModeAntiAlias);

    // Background
    SolidBrush bgBrush(Color(100, 0, 0, 20));

    Gdiplus::Rect gRect(
        static_cast<INT>(rect.left),
        static_cast<INT>(rect.top),
        static_cast<INT>(rect.right - rect.left),
        static_cast<INT>(rect.bottom - rect.top)
    );
    g.FillRectangle(&bgBrush, gRect);


    if (goals.empty()) {
        FontFamily fontFamily(L"Segoe UI");
        Font font(&fontFamily, 12, FontStyleRegular, UnitPixel);
        SolidBrush textBrush(Color(255, 150, 150, 150));

        g.DrawString(L"No goals yet!\nAdd your first\nfinancial goal.", -1, &font,
            PointF(rect.left + 20, rect.top + 50), &textBrush);
        return;
    }

    FontFamily fontFamily(L"Segoe UI");
    Font titleFont(&fontFamily, 14, FontStyleBold, UnitPixel);
    Font dataFont(&fontFamily, 10, FontStyleRegular, UnitPixel);

    SolidBrush titleBrush(Color(255, 0, 255, 255));
    SolidBrush textBrush(Color(255, 255, 255, 255));

    int y = rect.top + 10;

    for (const auto& goal : goals) {
        if (y > rect.bottom - 60) break; // Don't overflow

        // Goal name
        g.DrawString(goal.name.c_str(), -1, &titleFont, PointF(rect.left + 10, y), &titleBrush);
        y += 20;

        // Progress bar
        Rect progressRect(rect.left + 10, y, 160, 15);
        double percentage = min((goal.currentAmount / goal.targetAmount) * 100, 100.0);

        // Background
        SolidBrush progressBg(Color(100, 100, 100, 100));
        g.FillRectangle(&progressBg, progressRect);

        // Fill
        if (percentage > 0) {
            int fillWidth = static_cast<int>(progressRect.Width * (percentage / 100.0));
            Rect fillRect(progressRect.X, progressRect.Y, fillWidth, progressRect.Height);

            Color fillColor = percentage >= 100 ? Color(255, 0, 255, 0) :
                percentage >= 75 ? Color(255, 255, 255, 0) :
                percentage >= 50 ? Color(255, 255, 165, 0) :
                Color(255, 0, 150, 255);

            SolidBrush fillBrush(fillColor);
            g.FillRectangle(&fillBrush, fillRect);
        }

        // Border
        Pen borderPen(Color(255, 0, 255, 255), 1);
        g.DrawRectangle(&borderPen, progressRect);

        y += 20;

        // Progress text
        wchar_t progressText[128];
        swprintf_s(progressText, L"$%.2f / $%.2f (%.1f%%)",
            goal.currentAmount, goal.targetAmount, percentage);
        g.DrawString(progressText, -1, &dataFont, PointF(rect.left + 10, y), &textBrush);

        y += 15;

        // Deadline
        if (!goal.deadline.empty()) {
            std::wstring deadlineText = L"📅 " + goal.deadline;
            g.DrawString(deadlineText.c_str(), -1, &dataFont,
                PointF(rect.left + 10, y), &textBrush);
        }

        y += 25;
    }
}

// Simple InputBox function (you'll need to implement this or use a proper dialog)
/*bool InputBox(HWND parent, const wchar_t* title, const wchar_t* prompt,
    wchar_t* buffer, int bufferSize) {
    // For simplicity, using a message box approach
    // In a real implementation, you'd create a proper input dialog
    return false; // Placeholder
}*/

// Function to show the goals dialog from main window
void TrackerWindow::ShowGoalsWindow() {
    GoalsDialog* pGoals = new GoalsDialog();

    DialogBoxParam(GetModuleHandle(nullptr),
        MAKEINTRESOURCE(IDD_GOALS_DIALOG),
        hwnd,
        GoalsDialog::DialogProc,
        (LPARAM)pGoals);

    delete pGoals;
}