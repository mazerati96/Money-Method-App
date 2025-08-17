#include <windows.h>
#include <gdiplus.h>
#include <vector>
#include <map>
#include <string>
#include <cmath>
#include "VisualizationHelper.h"

#pragma comment (lib,"Gdiplus.lib")
using namespace Gdiplus;

// Enhanced Pie Chart Window Procedure
LRESULT CALLBACK PieChartWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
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

        // Anti-aliasing for smooth graphics
        g.SetSmoothingMode(SmoothingModeAntiAlias);

        // Gradient background
        LinearGradientBrush bgBrush(Point(0, 0), Point(640, 480),
            Color(255, 20, 20, 40), Color(255, 0, 0, 0));
        g.FillRectangle(&bgBrush, 0, 0, 640, 480);

        // Calculate total
        double total = 0.0;
        for (const auto& p : *data) total += p.second;
        if (total <= 0) break;

        // Colors for pie slices
        Color colors[] = {
            Color(255, 0, 255, 255),    // Cyan
            Color(255, 255, 100, 0),    // Orange
            Color(255, 0, 255, 0),      // Green
            Color(255, 255, 0, 255),    // Magenta
            Color(255, 255, 255, 0),    // Yellow
            Color(255, 100, 149, 237),  // Cornflower Blue
            Color(255, 255, 20, 147),   // Deep Pink
            Color(255, 50, 205, 50)     // Lime Green
        };

        int centerX = 300, centerY = 200, radius = 120;
        float startAngle = 0.0f;

        // Draw pie slices with shadow effect
        for (size_t i = 0; i < data->size(); ++i) {
            double percentage = (*data)[i].second / total;
            float sweepAngle = static_cast<float>(percentage * 360.0);

            // Shadow
            SolidBrush shadowBrush(Color(100, 0, 0, 0));
            g.FillPie(&shadowBrush, centerX - radius + 3, centerY - radius + 3,
                radius * 2, radius * 2, startAngle, sweepAngle);

            // Main slice
            SolidBrush brush(colors[i % 8]);
            g.FillPie(&brush, centerX - radius, centerY - radius,
                radius * 2, radius * 2, startAngle, sweepAngle);

            // Outline
            Pen outlinePen(Color(255, 255, 255, 255), 2);
            g.DrawPie(&outlinePen, centerX - radius, centerY - radius,
                radius * 2, radius * 2, startAngle, sweepAngle);

            startAngle += sweepAngle;
        }

        // Draw legend with enhanced styling
        FontFamily fontFamily(L"Segoe UI");
        Font font(&fontFamily, 12, FontStyleBold, UnitPixel);
        Font valueFont(&fontFamily, 10, FontStyleRegular, UnitPixel);
        SolidBrush textBrush(Color(255, 255, 255, 255));

        int legendX = 450, legendY = 50;
        for (size_t i = 0; i < data->size(); ++i) {
            // Color box
            SolidBrush colorBrush(colors[i % 8]);
            g.FillRectangle(&colorBrush, legendX, legendY + i * 30, 15, 15);

            // Border around color box
            Pen borderPen(Color(255, 255, 255, 255), 1);
            g.DrawRectangle(&borderPen, legendX, legendY + i * 30, 15, 15);

            // Text
            std::wstring label = (*data)[i].first;
            g.DrawString(label.c_str(), -1, &font,
                PointF(legendX + 25, legendY + i * 30), &textBrush);

            // Value
            wchar_t valueText[64];
            swprintf_s(valueText, L"$%.2f (%.1f%%)", (*data)[i].second,
                ((*data)[i].second / total) * 100);
            g.DrawString(valueText, -1, &valueFont,
                PointF(legendX + 25, legendY + i * 30 + 15), &textBrush);
        }

        // Title
        Font titleFont(&fontFamily, 18, FontStyleBold, UnitPixel);
        SolidBrush titleBrush(Color(255, 0, 255, 255));
        g.DrawString(L"Spending Distribution", -1, &titleFont,
            PointF(200, 20), &titleBrush);

        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HDC hdcStatic = (HDC)wParam;
        SetTextColor(hdcStatic, RGB(0, 255, 255)); // Cyan text
        SetBkMode(hdcStatic, TRANSPARENT);
        return (LRESULT)GetStockObject(BLACK_BRUSH);
    }

    case WM_CTLCOLOREDIT: {
        HDC hdcEdit = (HDC)wParam;
        SetTextColor(hdcEdit, RGB(0, 255, 255)); // Cyan text
        SetBkColor(hdcEdit, RGB(0, 0, 0));       // Black background
        return (LRESULT)GetStockObject(BLACK_BRUSH);
    }

    case WM_DESTROY:
        data = nullptr;
        break;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

// Enhanced Transaction History Window
LRESULT CALLBACK TransactionHistoryProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    struct TransactionData {
        std::wstring type;
        double amount;
        std::wstring category;
        std::wstring date;
        std::wstring description;
    };

    static std::vector<TransactionData>* transactions = nullptr;
    static int scrollPos = 0;

    switch (msg) {
    case WM_CREATE: {
        transactions = (std::vector<TransactionData>*)((CREATESTRUCT*)lParam)->lpCreateParams;

        // Add vertical scrollbar
        SetWindowLong(hwnd, GWL_STYLE, GetWindowLong(hwnd, GWL_STYLE) | WS_VSCROLL);

        SCROLLINFO si = {};
        si.cbSize = sizeof(si);
        si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
        si.nMin = 0;
        si.nMax = transactions ? (int)transactions->size() : 0;
        si.nPage = 10; // Show 10 transactions at a time
        si.nPos = 0;
        SetScrollInfo(hwnd, SB_VERT, &si, TRUE);

        return 0;
    }

    case WM_VSCROLL: {
        SCROLLINFO si = {};
        si.cbSize = sizeof(si);
        si.fMask = SIF_ALL;
        GetScrollInfo(hwnd, SB_VERT, &si);

        int oldPos = si.nPos;

        switch (LOWORD(wParam)) {
        case SB_LINEUP:   si.nPos -= 1; break;
        case SB_LINEDOWN: si.nPos += 1; break;
        case SB_PAGEUP:   si.nPos -= si.nPage; break;
        case SB_PAGEDOWN: si.nPos += si.nPage; break;
        case SB_THUMBTRACK: si.nPos = si.nTrackPos; break;
        }

        si.nPos = max(si.nMin, min(si.nPos, si.nMax - (int)si.nPage + 1));

        if (si.nPos != oldPos) {
            SetScrollInfo(hwnd, SB_VERT, &si, TRUE);
            scrollPos = si.nPos;
            InvalidateRect(hwnd, NULL, TRUE);
        }
        return 0;
    }

    case WM_PAINT: {
        if (!transactions || transactions->empty()) break;

        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        Graphics g(hdc);

        g.SetSmoothingMode(SmoothingModeAntiAlias);

        // Gradient background
        LinearGradientBrush bgBrush(Point(0, 0), Point(800, 600),
            Color(255, 10, 10, 20), Color(255, 0, 0, 0));
        g.FillRectangle(&bgBrush, 0, 0, 800, 600);

        FontFamily fontFamily(L"Segoe UI");
        Font headerFont(&fontFamily, 14, FontStyleBold, UnitPixel);
        Font dataFont(&fontFamily, 11, FontStyleRegular, UnitPixel);

        SolidBrush headerBrush(Color(255, 0, 255, 255));
        SolidBrush incomeBrush(Color(255, 0, 255, 0));
        SolidBrush expenseBrush(Color(255, 255, 100, 100));
        SolidBrush dateBrush(Color(255, 200, 200, 200));

        // Draw header
        g.DrawString(L"Transaction History", -1, &headerFont, PointF(20, 10), &headerBrush);

        // Column headers
        int y = 50;
        g.DrawString(L"Date", -1, &dataFont, PointF(20, y), &headerBrush);
        g.DrawString(L"Type", -1, &dataFont, PointF(120, y), &headerBrush);
        g.DrawString(L"Category", -1, &dataFont, PointF(200, y), &headerBrush);
        g.DrawString(L"Amount", -1, &dataFont, PointF(320, y), &headerBrush);
        g.DrawString(L"Description", -1, &dataFont, PointF(420, y), &headerBrush);

        // Draw transactions
        y = 80;
        int visibleCount = min(15, (int)transactions->size() - scrollPos);

        for (int i = 0; i < visibleCount; ++i) {
            int txIndex = scrollPos + i;
            if (txIndex >= transactions->size()) break;

            const auto& tx = (*transactions)[txIndex];

            // Alternating row background
            if (i % 2 == 0) {
                SolidBrush rowBrush(Color(30, 255, 255, 255));
                g.FillRectangle(&rowBrush, 10, y - 5, 750, 25);
            }

            // Choose color based on transaction type
            SolidBrush* amountBrush = (tx.type == L"Income") ? &incomeBrush : &expenseBrush;

            g.DrawString(tx.date.c_str(), -1, &dataFont, PointF(20, y), &dateBrush);
            g.DrawString(tx.type.c_str(), -1, &dataFont, PointF(120, y), &headerBrush);
            g.DrawString(tx.category.c_str(), -1, &dataFont, PointF(200, y), &headerBrush);

            wchar_t amountText[32];
            swprintf_s(amountText, L"$%.2f", tx.amount);
            g.DrawString(amountText, -1, &dataFont, PointF(320, y), amountBrush);

            g.DrawString(tx.description.c_str(), -1, &dataFont, PointF(420, y), &dateBrush);

            y += 30;
        }

        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HDC hdcStatic = (HDC)wParam;
        SetTextColor(hdcStatic, RGB(0, 255, 255)); // Cyan text
        SetBkMode(hdcStatic, TRANSPARENT);
        return (LRESULT)GetStockObject(BLACK_BRUSH);
    }

    case WM_CTLCOLOREDIT: {
        HDC hdcEdit = (HDC)wParam;
        SetTextColor(hdcEdit, RGB(0, 255, 255)); // Cyan text
        SetBkColor(hdcEdit, RGB(0, 0, 0));       // Black background
        return (LRESULT)GetStockObject(BLACK_BRUSH);
    }

    case WM_MOUSEWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        SendMessage(hwnd, WM_VSCROLL, delta > 0 ? SB_LINEUP : SB_LINEDOWN, 0);
        return 0;
    }

    case WM_DESTROY:
        transactions = nullptr;
        break;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}