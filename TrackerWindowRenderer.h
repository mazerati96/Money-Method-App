#pragma once
#include <windows.h>
#include <gdiplus.h>
#include <string>
#include <vector>
#include <map>
#include "Transaction.h"

using namespace Gdiplus;

// Forward declarations
class TrackerWindow;

struct AIDialogData {
    std::wstring content;
    std::wstring title;
};

struct CategoryBudgetData {
    std::wstring category;
    double amount;
    bool confirmed;
};



class TrackerWindowRenderer {
public:
    TrackerWindowRenderer();
    ~TrackerWindowRenderer();

    // Main rendering functions
    static void DrawFinancialGraphics(Graphics& g, const RECT& clientRect);
    static void DrawGradientBackground(Graphics& g, const Rect& rect);
    static void DrawAnimatedProgressBar(Graphics& g, const Rect& rect, double percentage);
    static void DrawBalanceVisualization(Graphics& g, const Rect& rect);
    static void DrawMiniSpendingChart(Graphics& g, const Rect& rect);
    static void DrawStatusIndicators(Graphics& g, const Rect& rect);

    // Custom dialog functions
    static void ShowCustomAIDialog(HWND parent, const std::wstring& content, const std::wstring& title);
    static void ShowCustomSummary(HWND parent, const std::wstring& summaryText);
    static void ShowCustomTrendAnalysis(HWND parent, const std::wstring& analysisText);

    // Window procedure callbacks for custom dialogs
    static LRESULT CALLBACK CustomAIDialogProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK CustomSummaryProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK CustomTrendAnalysisProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK CategoryBudgetDialogProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK CategoryBudgetViewProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

    // Chart and graph windows
    static void ShowSpendingGraph(HWND parent, const std::vector<Transaction>& transactions);
    static void ShowPieChart(HWND parent, const std::map<std::wstring, double>& categoryTotals);
    static void ShowTransactionHistory(HWND parent, const std::vector<Transaction>& transactions);
    static void ShowCategoryBudgetsDetailed(HWND parent, TrackerWindow* tracker);

    // Helper functions for rendering
    static std::map<std::wstring, double> GetCategoryTotals(const std::vector<Transaction>& transactions);
    static std::wstring FormatCurrency(double amount);
    static std::wstring GetCurrentDate();

private:
    // Window class registration helpers
    static bool RegisterCustomDialogClasses();
    static bool s_classesRegistered;
};

// External window procedures that need to be accessible
LRESULT CALLBACK GraphWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK PieChartWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK TransactionHistoryProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
UINT_PTR CALLBACK FileDialogHookProc(HWND hdlg, UINT uiMsg, WPARAM wParam, LPARAM lParam);