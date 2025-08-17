#include "TrackerWindowRenderer.h"
#include "TrackerWindow.h"
#include "FinancialAssistant.h"
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <uxtheme.h>

#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "Gdiplus.lib")

bool TrackerWindowRenderer::s_classesRegistered = false;

TrackerWindowRenderer::TrackerWindowRenderer() {
    RegisterCustomDialogClasses();
}

TrackerWindowRenderer::~TrackerWindowRenderer() {
}

bool TrackerWindowRenderer::RegisterCustomDialogClasses() {
    if (s_classesRegistered) return true;

    HINSTANCE hInstance = GetModuleHandle(nullptr);

    // Register AI Dialog class
    WNDCLASS wc = {};
    wc.lpfnWndProc = CustomAIDialogProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"CustomAIDialog";
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClass(&wc);

    // Register Summary Window class
    wc.lpfnWndProc = CustomSummaryProc;
    wc.lpszClassName = L"CustomSummaryWindow";
    RegisterClass(&wc);

    // Register Trend Analysis class
    wc.lpfnWndProc = CustomTrendAnalysisProc;
    wc.lpszClassName = L"CustomTrendAnalysisWindow";
    RegisterClass(&wc);

    // Register Category Budget Dialog class
    wc.lpfnWndProc = CategoryBudgetDialogProc;
    wc.lpszClassName = L"CategoryBudgetDialog";
    RegisterClass(&wc);

    // Register Category Budget View class
    wc.lpfnWndProc = CategoryBudgetViewProc;
    wc.lpszClassName = L"CategoryBudgetViewWindow";
    RegisterClass(&wc);

    // Register Graph Window class
    wc.lpfnWndProc = GraphWindowProc;
    wc.lpszClassName = L"GraphWindowClass";
    RegisterClass(&wc);

    // Register Pie Chart Window class
    wc.lpfnWndProc = PieChartWindowProc;
    wc.lpszClassName = L"PieChartWindowClass";
    RegisterClass(&wc);

    // Register Transaction History class
    wc.lpfnWndProc = TransactionHistoryProc;
    wc.lpszClassName = L"HistoryWindowClass";
    RegisterClass(&wc);

    s_classesRegistered = true;
    return true;
}

void TrackerWindowRenderer::DrawFinancialGraphics(Graphics& g, const RECT& clientRect) {
    // 1. Fill entire background with dark tone
    SolidBrush bgBrush(Color(255, 0, 10, 10));  // Deep Matrix black-cyan
    g.FillRectangle(&bgBrush, Rect(
        clientRect.left,
        clientRect.top,
        clientRect.right - clientRect.left,
        clientRect.bottom - clientRect.top
    ));

    // 2. Simulate falling data columns (like Matrix rain)
    static int tick = 0;
    tick = (tick + 1) % 1000;  // Used for shifting offsets

    for (int x = 30; x < clientRect.right - 30; x += 25) {
        int columnOffset = (tick + (x % 7) * 20) % 60;

        for (int y = clientRect.top + columnOffset; y < clientRect.bottom - 40; y += 60) {
            int barHeight = 40;
            LinearGradientBrush barBrush(
                Point(x, y),
                Point(x, y + barHeight),
                Color(0, 0, 255, 255),        // Transparent top
                Color(160, 0, 255, 255));     // Cyan glow
            g.FillRectangle(&barBrush, Rect(x, y, 4, barHeight));
        }
    }

    // 3. Optional glowing edge frame
    Pen framePen(Color(60, 0, 255, 255), 1);
    g.DrawRectangle(&framePen, Rect(
        5,
        5,
        clientRect.right - 10,
        clientRect.bottom - 10
    ));
}

void TrackerWindowRenderer::DrawGradientBackground(Graphics& g, const Rect& rect) {
    LinearGradientBrush brush(Point(rect.X, rect.Y), Point(rect.X, rect.Y + rect.Height),
        Color(255, 20, 20, 40), Color(255, 0, 0, 0));
    g.FillRectangle(&brush, rect);
}

void TrackerWindowRenderer::DrawAnimatedProgressBar(Graphics& g, const Rect& rect, double percentage) {
    // Background
    SolidBrush bgBrush(Color(100, 50, 50, 50));
    g.FillRectangle(&bgBrush, rect);

    // Progress fill with gradient
    if (percentage > 0) {
        int fillWidth = static_cast<int>(rect.Width * min(percentage / 100.0, 1.0));
        Rect fillRect(rect.X, rect.Y, fillWidth, rect.Height);

        Color startColor = percentage > 80 ? Color(255, 255, 0, 0) :
            percentage > 60 ? Color(255, 255, 165, 0) :
            Color(255, 0, 255, 0);
        Color endColor = Color(100, startColor.GetR(), startColor.GetG(), startColor.GetB());

        LinearGradientBrush fillBrush(Point(fillRect.X, fillRect.Y),
            Point(fillRect.X, fillRect.Y + fillRect.Height),
            startColor, endColor);
        g.FillRectangle(&fillBrush, fillRect);
    }

    // Border
    Pen borderPen(Color(255, 0, 255, 255), 2);
    g.DrawRectangle(&borderPen, rect);

    // Percentage text
    FontFamily fontFamily(L"Segoe UI");
    Font font(&fontFamily, 10, FontStyleBold, UnitPixel);
    SolidBrush textBrush(Color(255, 255, 255, 255));

    wchar_t percentText[16];
    swprintf_s(percentText, L"%.1f%%", percentage);

    RectF textRect(rect.X, rect.Y, rect.Width, rect.Height);
    StringFormat format;
    format.SetAlignment(StringAlignmentCenter);
    format.SetLineAlignment(StringAlignmentCenter);

    g.DrawString(percentText, -1, &font, textRect, &format, &textBrush);
}

void TrackerWindowRenderer::DrawBalanceVisualization(Graphics& g, const Rect& rect) {
    // Create a thermometer-style balance indicator
    SolidBrush bgBrush(Color(50, 100, 100, 100));
    g.FillRectangle(static_cast<Brush*>(&bgBrush), rect);

    // Draw border
    Pen borderPen(Color(255, 0, 255, 255), 2);
    g.DrawRectangle(&borderPen, rect);

    // Add label
    FontFamily fontFamily(L"Segoe UI");
    Font font(&fontFamily, 12, FontStyleBold, UnitPixel);
    SolidBrush textBrush(Color(255, 255, 255, 255));

    StringFormat format;
    format.SetAlignment(StringAlignmentCenter);
    format.SetLineAlignment(StringAlignmentCenter);

    RectF textRect(static_cast<REAL>(rect.X), static_cast<REAL>(rect.Y - 25),
        static_cast<REAL>(rect.Width), 20);
    g.DrawString(L"Financial Health", -1, &font, textRect, &format, &textBrush);
}

void TrackerWindowRenderer::DrawMiniSpendingChart(Graphics& g, const Rect& rect) {
    // Background
    SolidBrush bgBrush(Color(80, 0, 0, 0));
    g.FillRectangle(static_cast<Brush*>(&bgBrush), rect);

    Pen borderPen(Color(255, 0, 255, 255), 1);
    g.DrawRectangle(&borderPen, rect);

    // Title
    FontFamily fontFamily(L"Segoe UI");
    Font font(&fontFamily, 9, FontStyleRegular, UnitPixel);
    SolidBrush textBrush(Color(255, 0, 255, 255));

    g.DrawString(L"Quick View", -1, &font,
        PointF(static_cast<REAL>(rect.X + 5), static_cast<REAL>(rect.Y - 15)),
        &textBrush);
}

void TrackerWindowRenderer::DrawStatusIndicators(Graphics& g, const Rect& rect) {
    FontFamily fontFamily(L"Segoe UI");
    Font font(&fontFamily, 11, FontStyleBold, UnitPixel);

    // Current date info
    std::wstring currentMonth = GetCurrentDate().substr(0, 7);
    wchar_t monthText[64];
    swprintf_s(monthText, L"🗓 Current Month: %s", currentMonth.c_str());
    SolidBrush monthBrush(Color(255, 0, 255, 255));
    g.DrawString(monthText, -1, &font,
        PointF(static_cast<REAL>(rect.X), static_cast<REAL>(rect.Y + 50)),
        &monthBrush);
}

std::map<std::wstring, double> TrackerWindowRenderer::GetCategoryTotals(const std::vector<Transaction>& transactions) {
    std::map<std::wstring, double> totals;

    for (const auto& tx : transactions) {
        if (tx.type == L"Expense") {
            totals[tx.category] += tx.amount;
        }
    }

    return totals;
}

std::wstring TrackerWindowRenderer::GetCurrentDate() {
    SYSTEMTIME st;
    GetLocalTime(&st);

    wchar_t dateStr[32];
    swprintf_s(dateStr, L"%04d-%02d-%02d", st.wYear, st.wMonth, st.wDay);
    return std::wstring(dateStr);
}

std::wstring TrackerWindowRenderer::FormatCurrency(double amount) {
    wchar_t formatted[32];
    swprintf_s(formatted, L"$%.2f", amount);
    return std::wstring(formatted);
}

void TrackerWindowRenderer::ShowCustomAIDialog(HWND parent, const std::wstring& content, const std::wstring& title) {
    RegisterCustomDialogClasses();

    // Create AI dialog data
    AIDialogData* dialogData = new AIDialogData;
    dialogData->content = content;
    dialogData->title = title;

    // Create AI dialog window
    HWND aiWnd = CreateWindowEx(
        WS_EX_DLGMODALFRAME,
        L"CustomAIDialog",
        title.c_str(),
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        250, 200, 650, 450,
        parent, nullptr, GetModuleHandle(nullptr), dialogData);

    if (aiWnd) {
        ShowWindow(aiWnd, SW_SHOW);
        UpdateWindow(aiWnd);
    }
}

LRESULT CALLBACK TrackerWindowRenderer::CustomAIDialogProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static AIDialogData* pData = nullptr;

    switch (msg) {
    case WM_CREATE: {
        pData = (AIDialogData*)((CREATESTRUCT*)lParam)->lpCreateParams;

        // Create buttons
        CreateWindow(L"BUTTON", L"Get Another Tip",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            150, 360, 120, 35, hwnd, (HMENU)1001, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"Close",
            WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
            290, 360, 100, 35, hwnd, (HMENU)IDOK, nullptr, nullptr);

        return 0;
    }

    case WM_PAINT: {
        if (!pData) break;

        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        Graphics g(hdc);
        g.SetSmoothingMode(SmoothingModeAntiAlias);

        RECT clientRect;
        GetClientRect(hwnd, &clientRect);

        // Animated background with AI theme
        LinearGradientBrush bgBrush(Point(0, 0), Point(clientRect.right, clientRect.bottom),
            Color(255, 0, 10, 20), Color(255, 10, 0, 30));
        g.FillRectangle(&bgBrush, 0, 0, clientRect.right, clientRect.bottom);

        // AI circuit pattern decoration
        Pen circuitPen(Color(50, 0, 255, 255), 1);
        for (int i = 50; i < clientRect.right; i += 100) {
            g.DrawLine(&circuitPen, i, 10, i + 50, 10);
            g.DrawLine(&circuitPen, i + 50, 10, i + 50, 30);
            g.DrawEllipse(&circuitPen, i + 45, 25, 10, 10);
        }

        // Title
        FontFamily titleFamily(L"Segoe UI");
        Font titleFont(&titleFamily, 18, FontStyleBold, UnitPixel);
        SolidBrush titleBrush(Color(255, 0, 255, 255));
        g.DrawString(L"🤖 AI Financial Assistant", -1, &titleFont, PointF(30, 50), &titleBrush);

        // Content area background
        SolidBrush contentBgBrush(Color(30, 0, 50, 100));
        g.FillRectangle(&contentBgBrush, 20, 90, clientRect.right - 40, 250);

        Pen contentBorderPen(Color(100, 0, 255, 255), 2);
        g.DrawRectangle(&contentBorderPen, 20, 90, clientRect.right - 40, 250);

        // AI content text
        FontFamily fontFamily(L"Segoe UI");
        Font font(&fontFamily, 11, FontStyleRegular, UnitPixel);
        SolidBrush textBrush(Color(255, 0, 255, 255));

        RectF textRect(30, 100, clientRect.right - 60, 230);
        g.DrawString(pData->content.c_str(), -1, &font, textRect, nullptr, &textBrush);

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_COMMAND: {
        switch (LOWORD(wParam)) {
        case 1001: { // Get Another Tip
            if (pData) {
                std::wstring newTip = FetchOnlineFinancialTip();
                pData->content = L"💬 AI Financial Assistant\n\n" + newTip;
                InvalidateRect(hwnd, nullptr, TRUE);
            }
            break;
        }
        case IDOK:
            DestroyWindow(hwnd);
            break;
        }
        break;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdcStatic = (HDC)wParam;
        SetTextColor(hdcStatic, RGB(0, 255, 255));
        SetBkMode(hdcStatic, TRANSPARENT);
        return (LRESULT)GetStockObject(BLACK_BRUSH);
    }

    case WM_KEYDOWN: {
        if (wParam == VK_ESCAPE) {
            DestroyWindow(hwnd);
        }
        return 0;
    }

    case WM_CLOSE:
    case WM_DESTROY:
        if (pData) {
            delete pData;
            pData = nullptr;
        }
        break;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

void TrackerWindowRenderer::ShowCustomSummary(HWND parent, const std::wstring& summaryText) {
    RegisterCustomDialogClasses();

    // Create summary data
    static std::wstring* pSummaryData = nullptr;
    if (pSummaryData) delete pSummaryData;
    pSummaryData = new std::wstring(summaryText);

    // Create summary window
    HWND summaryWnd = CreateWindowEx(
        WS_EX_DLGMODALFRAME,
        L"CustomSummaryWindow",
        L"📊 Financial Summary",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        300, 150, 600, 500,
        parent, nullptr, GetModuleHandle(nullptr), pSummaryData);

    if (summaryWnd) {
        ShowWindow(summaryWnd, SW_SHOW);
        UpdateWindow(summaryWnd);
    }
}

LRESULT CALLBACK TrackerWindowRenderer::CustomSummaryProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static std::wstring* pSummaryText = nullptr;

    switch (msg) {
    case WM_CREATE: {
        pSummaryText = (std::wstring*)((CREATESTRUCT*)lParam)->lpCreateParams;

        // Create close button
        CreateWindow(L"BUTTON", L"Close",
            WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
            250, 420, 100, 35, hwnd, (HMENU)IDOK, nullptr, nullptr);

        return 0;
    }

    case WM_PAINT: {
        if (!pSummaryText) break;

        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        Graphics g(hdc);
        g.SetSmoothingMode(SmoothingModeAntiAlias);

        RECT clientRect;
        GetClientRect(hwnd, &clientRect);

        // Background gradient
        LinearGradientBrush bgBrush(Point(0, 0), Point(clientRect.right, clientRect.bottom),
            Color(255, 0, 0, 0), Color(255, 20, 20, 40));
        g.FillRectangle(&bgBrush, 0, 0, clientRect.right, clientRect.bottom);

        // Title
        FontFamily titleFamily(L"Segoe UI");
        Font titleFont(&titleFamily, 16, FontStyleBold, UnitPixel);
        SolidBrush titleBrush(Color(255, 0, 255, 255));
        g.DrawString(L"📊 Financial Summary Report", -1, &titleFont, PointF(20, 20), &titleBrush);

        // Summary text
        FontFamily fontFamily(L"Consolas");
        Font font(&fontFamily, 12, FontStyleRegular, UnitPixel);
        SolidBrush textBrush(Color(255, 0, 255, 255));

        RectF textRect(20, 60, clientRect.right - 40, clientRect.bottom - 120);
        g.DrawString(pSummaryText->c_str(), -1, &font, textRect, nullptr, &textBrush);

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_COMMAND: {
        if (LOWORD(wParam) == IDOK) {
            DestroyWindow(hwnd);
        }
        break;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdcStatic = (HDC)wParam;
        SetTextColor(hdcStatic, RGB(0, 255, 255));
        SetBkMode(hdcStatic, TRANSPARENT);
        return (LRESULT)GetStockObject(BLACK_BRUSH);
    }

    case WM_KEYDOWN: {
        if (wParam == VK_ESCAPE || wParam == VK_RETURN) {
            DestroyWindow(hwnd);
        }
        return 0;
    }

    case WM_CLOSE:
    case WM_DESTROY:
        if (pSummaryText) {
            delete pSummaryText;
            pSummaryText = nullptr;
        }
        break;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

void TrackerWindowRenderer::ShowCustomTrendAnalysis(HWND parent, const std::wstring& analysisText) {
    RegisterCustomDialogClasses();

    // Create trend analysis data
    static std::wstring* pAnalysisData = nullptr;
    if (pAnalysisData) delete pAnalysisData;
    pAnalysisData = new std::wstring(analysisText);

    // Create trend analysis window
    HWND trendWnd = CreateWindowEx(
        WS_EX_DLGMODALFRAME,
        L"CustomTrendAnalysisWindow",
        L"📈 Trend Analysis",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        200, 100, 700, 600,
        parent, nullptr, GetModuleHandle(nullptr), pAnalysisData);

    if (trendWnd) {
        ShowWindow(trendWnd, SW_SHOW);
        UpdateWindow(trendWnd);
    }
}

LRESULT CALLBACK TrackerWindowRenderer::CustomTrendAnalysisProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static std::wstring* pAnalysisText = nullptr;
    switch (msg) {
    case WM_CREATE: {
        pAnalysisText = (std::wstring*)((CREATESTRUCT*)lParam)->lpCreateParams;
        // Create close button
        CreateWindow(L"BUTTON", L"Close",
            WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
            300, 520, 100, 35, hwnd, (HMENU)IDOK, nullptr, nullptr);
        return 0;
    }
    case WM_PAINT: {
        if (!pAnalysisText) break;
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        Graphics g(hdc);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        RECT clientRect;
        GetClientRect(hwnd, &clientRect);
        // Trend-themed background
        LinearGradientBrush bgBrush(Point(0, 0), Point(clientRect.right, clientRect.bottom),
            Color(255, 0, 20, 0), Color(255, 0, 0, 20));
        g.FillRectangle(&bgBrush, 0, 0, clientRect.right, clientRect.bottom);
        // CHANGED: Purple trend line decoration instead of green
        Pen trendPen(Color(80, 128, 0, 255), 2);  // Changed from (80, 0, 255, 100) to purple
        for (int i = 50; i < clientRect.right - 50; i += 80) {
            g.DrawLine(&trendPen, i, 30, i + 60, 20);
            g.DrawLine(&trendPen, i + 60, 20, i + 120, 35);
        }
        // Title
        FontFamily titleFamily(L"Segoe UI");
        Font titleFont(&titleFamily, 18, FontStyleBold, UnitPixel);
        SolidBrush titleBrush(Color(255, 0, 255, 255));
        g.DrawString(L"📈 Financial Trend Analysis", -1, &titleFont, PointF(30, 50), &titleBrush);
        // Analysis text area
        SolidBrush contentBgBrush(Color(25, 0, 50, 0));
        g.FillRectangle(&contentBgBrush, 20, 90, clientRect.right - 40, 400);
        // CHANGED: Purple content border instead of green
        Pen contentBorderPen(Color(100, 128, 0, 255), 2);  // Changed from (100, 0, 255, 100) to purple
        g.DrawRectangle(&contentBorderPen, 20, 90, clientRect.right - 40, 400);
        // Analysis content
        FontFamily fontFamily(L"Consolas");
        Font font(&fontFamily, 11, FontStyleRegular, UnitPixel);
        SolidBrush textBrush(Color(255, 0, 255, 255));
        RectF textRect(30, 100, clientRect.right - 60, 380);
        g.DrawString(pAnalysisText->c_str(), -1, &font, textRect, nullptr, &textBrush);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_COMMAND: {
        if (LOWORD(wParam) == IDOK) {
            DestroyWindow(hwnd);
        }
        break;
    }
    case WM_CTLCOLORSTATIC: {
        HDC hdcStatic = (HDC)wParam;
        SetTextColor(hdcStatic, RGB(0, 255, 255));
        SetBkMode(hdcStatic, TRANSPARENT);
        return (LRESULT)GetStockObject(BLACK_BRUSH);
    }
    case WM_KEYDOWN: {
        if (wParam == VK_ESCAPE || wParam == VK_RETURN) {
            DestroyWindow(hwnd);
        }
        return 0;
    }
    case WM_CLOSE:
    case WM_DESTROY:
        if (pAnalysisText) {
            delete pAnalysisText;
            pAnalysisText = nullptr;
        }
        break;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK TrackerWindowRenderer::CategoryBudgetDialogProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static CategoryBudgetData* pData = nullptr;
    static HWND hCategoryEdit = nullptr;
    static HWND hAmountEdit = nullptr;
    static HWND hCategoryCombo = nullptr;

    switch (msg) {
    case WM_CREATE: {
        pData = (CategoryBudgetData*)((CREATESTRUCT*)lParam)->lpCreateParams;

        // Title
        CreateWindow(L"STATIC", L"Set Budget for Category",
            WS_CHILD | WS_VISIBLE | SS_CENTER,
            50, 20, 300, 25, hwnd, nullptr, nullptr, nullptr);

        // Category section
        CreateWindow(L"STATIC", L"Category:",
            WS_CHILD | WS_VISIBLE,
            20, 60, 80, 20, hwnd, nullptr, nullptr, nullptr);

        // Category combo box with existing categories
        hCategoryCombo = CreateWindow(L"COMBOBOX", nullptr,
            CBS_DROPDOWN | WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_AUTOHSCROLL,
            110, 55, 200, 150, hwnd, (HMENU)1001, nullptr, nullptr);

        // Add default categories to combo
        const wchar_t* categories[] = {
            L"Groceries", L"Mortgage/Rent", L"Utilities", L"Phone/Internet",
            L"Transportation", L"Healthcare", L"Entertainment", L"Dining Out",
            L"Clothing", L"Insurance", L"Debt Payment", L"Education",
            L"Home Improvement", L"Travel", L"Gifts", L"Personal Care",
            L"Other"
        };

        for (const auto& category : categories) {
            SendMessage(hCategoryCombo, CB_ADDSTRING, 0, (LPARAM)category);
        }

        // Amount section
        CreateWindow(L"STATIC", L"Budget Amount:",
            WS_CHILD | WS_VISIBLE,
            20, 100, 100, 20, hwnd, nullptr, nullptr, nullptr);

        hAmountEdit = CreateWindow(L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER,
            130, 95, 100, 25, hwnd, (HMENU)1002, nullptr, nullptr);

        CreateWindow(L"STATIC", L"$",
            WS_CHILD | WS_VISIBLE,
            110, 100, 15, 20, hwnd, nullptr, nullptr, nullptr);

        // Buttons
        CreateWindow(L"BUTTON", L"Set Budget",
            WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
            80, 150, 100, 35, hwnd, (HMENU)IDOK, nullptr, nullptr);

        CreateWindow(L"BUTTON", L"Cancel",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            200, 150, 100, 35, hwnd, (HMENU)IDCANCEL, nullptr, nullptr);

        SetFocus(hCategoryCombo);
        return 0;
    }

    case WM_COMMAND: {
        switch (LOWORD(wParam)) {
        case IDOK: {
            if (!pData) break;

            // Get category
            wchar_t categoryBuffer[128] = L"";
            GetWindowText(hCategoryCombo, categoryBuffer, 128);

            if (wcslen(categoryBuffer) == 0) {
                MessageBox(hwnd, L"Please enter or select a category!", L"Input Required", MB_ICONWARNING);
                SetFocus(hCategoryCombo);
                return 0;
            }

            // Get amount
            wchar_t amountBuffer[32] = L"";
            GetWindowText(hAmountEdit, amountBuffer, 32);
            double amount = _wtof(amountBuffer);

            if (amount <= 0) {
                MessageBox(hwnd, L"Please enter a valid budget amount!", L"Invalid Amount", MB_ICONWARNING);
                SetFocus(hAmountEdit);
                return 0;
            }

            // Store results
            pData->category = categoryBuffer;
            pData->amount = amount;
            pData->confirmed = true;

            PostMessage(hwnd, WM_CLOSE, 0, 0);
            return 0;
        }

        case IDCANCEL:
            if (pData) {
                pData->confirmed = false;
            }
            PostMessage(hwnd, WM_CLOSE, 0, 0);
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

    case WM_CTLCOLOREDIT: {
        HDC hdcEdit = (HDC)wParam;
        SetTextColor(hdcEdit, RGB(0, 255, 255));
        SetBkColor(hdcEdit, RGB(0, 0, 0));
        return (LRESULT)GetStockObject(BLACK_BRUSH);
    }

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        pData = nullptr;
        hCategoryEdit = nullptr;
        hAmountEdit = nullptr;
        hCategoryCombo = nullptr;
        return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK TrackerWindowRenderer::CategoryBudgetViewProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static TrackerWindow* pTracker = nullptr;

    switch (msg) {
    case WM_CREATE: {
        pTracker = (TrackerWindow*)((CREATESTRUCT*)lParam)->lpCreateParams;
        return 0;
    }

    case WM_PAINT: {
        if (!pTracker) break;

        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        Graphics g(hdc);
        g.SetSmoothingMode(SmoothingModeAntiAlias);

        RECT clientRect;
        GetClientRect(hwnd, &clientRect);

        // Background gradient
        LinearGradientBrush bgBrush(Point(0, 0), Point(clientRect.right, clientRect.bottom),
            Color(255, 20, 20, 40), Color(255, 0, 0, 0));
        g.FillRectangle(&bgBrush, 0, 0, clientRect.right, clientRect.bottom);

        // Title
        FontFamily titleFamily(L"Segoe UI");
        Font titleFont(&titleFamily, 18, FontStyleBold, UnitPixel);
        SolidBrush titleBrush(Color(255, 0, 255, 255));
        g.DrawString(L"📊 Category Budget Overview", -1, &titleFont, PointF(20, 20), &titleBrush);

        // Budget details - NOW WITH ACTUAL DATA
        FontFamily fontFamily(L"Segoe UI");
        Font headerFont(&fontFamily, 12, FontStyleBold, UnitPixel);
        Font normalFont(&fontFamily, 11, FontStyleRegular, UnitPixel);

        int yPos = 70;
        int rowHeight = 80;

        // Get the category budgets from TrackerWindow
        auto& categoryBudgets = pTracker->categoryBudgets;  // Access the public member

        if (categoryBudgets.empty()) {
            // Show message when no budgets are set
            SolidBrush noBudgetBrush(Color(200, 255, 255, 0));
            g.DrawString(L"No category budgets set yet.", -1, &headerFont,
                PointF(20, yPos), &noBudgetBrush);
            g.DrawString(L"Use '🎯 Category Budget' button to create your first budget.", -1, &normalFont,
                PointF(20, yPos + 25), &noBudgetBrush);
        }
        else {
            // Display each budget with progress bar
            for (const auto& [category, goal] : categoryBudgets) {
                // Calculate current spending percentage
                double percentage = goal.budgetAmount > 0 ? (goal.spentAmount / goal.budgetAmount) * 100.0 : 0.0;

                // Category name
                SolidBrush categoryBrush(Color(255, 0, 255, 255));
                g.DrawString(category.c_str(), -1, &headerFont,
                    PointF(20, yPos), &categoryBrush);

                // Progress bar background
                Rect progressRect(20, yPos + 25, 400, 20);
                SolidBrush progressBgBrush(Color(100, 50, 50, 50));
                g.FillRectangle(&progressBgBrush, progressRect);

                // Progress bar fill
                if (percentage > 0) {
                    int fillWidth = static_cast<int>(progressRect.Width * min(percentage / 100.0, 1.0));
                    Rect fillRect(progressRect.X, progressRect.Y, fillWidth, progressRect.Height);

                    // Color based on percentage
                    Color fillColor;
                    if (percentage >= 100) {
                        fillColor = Color(255, 255, 0, 0);    // Red - over budget
                    }
                    else if (percentage >= 90) {
                        fillColor = Color(255, 255, 165, 0);  // Orange - near limit
                    }
                    else if (percentage >= 75) {
                        fillColor = Color(255, 255, 255, 0);  // Yellow - high usage
                    }
                    else {
                        fillColor = Color(255, 0, 255, 0);    // Green - safe
                    }

                    LinearGradientBrush fillBrush(Point(fillRect.X, fillRect.Y),
                        Point(fillRect.X, fillRect.Y + fillRect.Height),
                        fillColor, Color(100, fillColor.GetR(), fillColor.GetG(), fillColor.GetB()));
                    g.FillRectangle(&fillBrush, fillRect);
                }

                // Progress bar border
                Pen borderPen(Color(255, 0, 255, 255), 2);
                g.DrawRectangle(&borderPen, progressRect);

                // Budget text info
                wchar_t budgetText[256];
                swprintf_s(budgetText, L"Spent: $%.2f / Budget: $%.2f (%.1f%%)",
                    goal.spentAmount, goal.budgetAmount, percentage);

                // Status color based on percentage
                Color textColor;
                if (percentage >= 100) {
                    textColor = Color(255, 255, 100, 100);   // Light red
                }
                else if (percentage >= 90) {
                    textColor = Color(255, 255, 200, 100);   // Light orange
                }
                else {
                    textColor = Color(255, 100, 255, 100);   // Light cyan
                }

                SolidBrush textBrush(textColor);
                g.DrawString(budgetText, -1, &normalFont,
                    PointF(20, yPos + 50), &textBrush);

                // Status indicator
                wchar_t statusText[64] = L"";
                if (percentage >= 100) {
                    wcscpy_s(statusText, L"❌ OVER BUDGET!");
                }
                else if (percentage >= 90) {
                    wcscpy_s(statusText, L"⚠️ Near Limit");
                }
                else if (percentage >= 75) {
                    wcscpy_s(statusText, L"⚠️ High Usage");
                }
                else {
                    wcscpy_s(statusText, L"✅ On Track");
                }

                g.DrawString(statusText, -1, &normalFont,
                    PointF(430, yPos + 30), &textBrush);

                yPos += rowHeight;

                // Don't overflow the window
                if (yPos > clientRect.bottom - 100) break;
            }
        }

        // Instructions at bottom
        SolidBrush instructBrush(Color(150, 100, 200, 255));
        g.DrawString(L"💡 Tip: Use '🎯 Category Budget' to add more categories or update existing ones",
            -1, &normalFont, PointF(20, clientRect.bottom - 40), &instructBrush);

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdcStatic = (HDC)wParam;
        SetTextColor(hdcStatic, RGB(0, 255, 255));
        SetBkMode(hdcStatic, TRANSPARENT);
        return (LRESULT)GetStockObject(BLACK_BRUSH);
    }

    case WM_KEYDOWN: {
        if (wParam == VK_ESCAPE || wParam == VK_RETURN) {
            DestroyWindow(hwnd);
        }
        return 0;
    }

    case WM_CLOSE:
    case WM_DESTROY:
        pTracker = nullptr;
        break;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

void TrackerWindowRenderer::ShowSpendingGraph(HWND parent, const std::vector<Transaction>& transactions) {
    RegisterCustomDialogClasses();

    static std::vector<std::pair<std::wstring, double>> graphData;
    graphData.clear();

    std::map<std::wstring, double> categoryTotals = GetCategoryTotals(transactions);
    for (const auto& entry : categoryTotals) {
        graphData.emplace_back(entry.first, entry.second);
    }

    HWND graphWnd = CreateWindowEx(
        0, L"GraphWindowClass", L"Spending Graph",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        200, 150, 640, 480,
        parent, nullptr, GetModuleHandle(nullptr), &graphData);

    if (graphWnd) {
        ShowWindow(graphWnd, SW_SHOW);
        UpdateWindow(graphWnd);
    }
}

void TrackerWindowRenderer::ShowPieChart(HWND parent, const std::map<std::wstring, double>& categoryTotals) {
    RegisterCustomDialogClasses();

    static std::vector<std::pair<std::wstring, double>> pieData;
    pieData.clear();

    for (const auto& entry : categoryTotals) {
        pieData.emplace_back(entry.first, entry.second);
    }

    HWND pieWnd = CreateWindowEx(0, L"PieChartWindowClass", L"Spending Pie Chart",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        250, 200, 680, 520,
        parent, nullptr, GetModuleHandle(nullptr), &pieData);

    if (pieWnd) {
        ShowWindow(pieWnd, SW_SHOW);
        UpdateWindow(pieWnd);
    }
}

void TrackerWindowRenderer::ShowTransactionHistory(HWND parent, const std::vector<Transaction>& transactions) {
    RegisterCustomDialogClasses();

    HWND historyWnd = CreateWindowEx(0, L"HistoryWindowClass", L"Transaction History",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        300, 250, 800, 600,
        parent, nullptr, GetModuleHandle(nullptr), const_cast<std::vector<Transaction>*>(&transactions));

    if (historyWnd) {
        ShowWindow(historyWnd, SW_SHOW);
        UpdateWindow(historyWnd);
    }
}

void TrackerWindowRenderer::ShowCategoryBudgetsDetailed(HWND parent, TrackerWindow* tracker) {
    RegisterCustomDialogClasses();

    HWND budgetViewWnd = CreateWindowEx(
        0, L"CategoryBudgetViewWindow", L"📊 Category Budget Details",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        300, 200, 700, 500,
        parent, nullptr, GetModuleHandle(nullptr), tracker);

    if (budgetViewWnd) {
        ShowWindow(budgetViewWnd, SW_SHOW);
        UpdateWindow(budgetViewWnd);
    }
}

// External window procedures
LRESULT CALLBACK GraphWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static std::vector<std::pair<std::wstring, double>>* data = nullptr;

    switch (msg) {
    case WM_CREATE:
        data = (std::vector<std::pair<std::wstring, double>>*)((CREATESTRUCT*)lParam)->lpCreateParams;
        return 0;

    case WM_PAINT: {
        if (!data || data->empty()) break;

        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        Graphics g(hdc);
        g.SetSmoothingMode(SmoothingModeAntiAlias);

        // Background
        LinearGradientBrush bgBrush(Point(0, 0), Point(640, 480),
            Color(255, 20, 20, 40), Color(255, 0, 0, 0));
        g.FillRectangle(&bgBrush, 0, 0, 640, 480);

        // Find max value
        double maxValue = 0;
        for (const auto& pair : *data) {
            maxValue = max(maxValue, pair.second);
        }

        if (maxValue == 0) {
            EndPaint(hwnd, &ps);
            break;
        }

        // Draw bars
        int barWidth = 60;
        int spacing = 20;
        int startX = 50;
        int maxBarHeight = 300;

        Color colors[] = {
            Color(255, 0, 255, 255), Color(255, 255, 100, 0), Color(255, 0, 255, 0),
            Color(255, 255, 0, 255), Color(255, 255, 255, 0), Color(255, 100, 149, 237)
        };

        FontFamily fontFamily(L"Segoe UI");
        Font font(&fontFamily, 10, FontStyleBold, UnitPixel);
        SolidBrush textBrush(Color(255, 255, 255, 255));

        for (size_t i = 0; i < data->size() && i < 8; ++i) {
            double value = (*data)[i].second;
            int barHeight = static_cast<int>((value / maxValue) * maxBarHeight);

            int x = startX + i * (barWidth + spacing);
            int y = 400 - barHeight;

            // Bar with gradient
            LinearGradientBrush barBrush(Point(x, y), Point(x, y + barHeight),
                colors[i % 6], Color(100, colors[i % 6].GetR(), colors[i % 6].GetG(), colors[i % 6].GetB()));
            g.FillRectangle(&barBrush, x, y, barWidth, barHeight);

            // Border
            Pen borderPen(Color(255, 255, 255, 255), 1);
            g.DrawRectangle(&borderPen, x, y, barWidth, barHeight);

            // Category label (rotated)
            g.TranslateTransform(x + barWidth / 2, 420);
            g.RotateTransform(-45);
            g.DrawString((*data)[i].first.c_str(), -1, &font, PointF(0, 0), &textBrush);
            g.ResetTransform();

            // Value label
            wchar_t valueText[32];
            swprintf_s(valueText, L"$%.0f", value);
            g.DrawString(valueText, -1, &font, PointF(x, y - 20), &textBrush);
        }

        // Title
        Font titleFont(&fontFamily, 16, FontStyleBold, UnitPixel);
        SolidBrush titleBrush(Color(255, 0, 255, 255));
        g.DrawString(L"Spending by Category", -1, &titleFont, PointF(200, 30), &titleBrush);

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdcStatic = (HDC)wParam;
        SetTextColor(hdcStatic, RGB(0, 255, 255));
        SetBkMode(hdcStatic, TRANSPARENT);
        return (LRESULT)GetStockObject(BLACK_BRUSH);
    }

    case WM_DESTROY:
        data = nullptr;
        break;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

UINT_PTR CALLBACK FileDialogHookProc(HWND hdlg, UINT uiMsg, WPARAM wParam, LPARAM lParam) {
    switch (uiMsg) {
    case WM_INITDIALOG: {
        SetWindowTheme(hdlg, L"DarkMode_Explorer", nullptr);
        return TRUE;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, RGB(0, 255, 255));
        SetBkColor(hdc, RGB(0, 0, 0));
        return (LRESULT)GetStockObject(BLACK_BRUSH);
    }
    }
}