#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <map>
#include <gdiplus.h>
#include "Transaction.h"
#include "TrackerWindowRenderer.h"

extern LRESULT CALLBACK GraphWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
extern LRESULT CALLBACK PieChartWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
extern LRESULT CALLBACK TransactionHistoryProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

class TrackerWindow {
public:
    bool Create(LPCWSTR title, DWORD style, int x, int y, int width, int height);
    void Show(int nCmdShow);
    int Run();

    struct CategoryBudget {
        double budgetAmount;
        double spentAmount;
        std::wstring category;
        CategoryBudget() : budgetAmount(0.0), spentAmount(0.0) {}
        CategoryBudget(double budget, const std::wstring& cat)
            : budgetAmount(budget), spentAmount(0.0), category(cat) {
        }
    };
    struct BudgetGoal {
        std::wstring category;
        double budgetAmount;
        double spentAmount;
    };
    std::map<std::wstring, BudgetGoal> categoryBudgets;
private:
    HWND FindNextTabStop(HWND hCurrent, bool bPrevious);
    void SetTabOrder();
    
    
  

    

    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam);
    // Add these to your TrackerWindow class declaration:

    
    
    // Core functions
    void UpdateLabels();
    void SaveData();
    void LoadData();
    void ResetData();

    // Enhanced display functions
   

    
    void ShowBudgetProgress();
    void ShowTrendAnalysis();
    //void InputBox();
    
   
    
    
    double balance = 0.0;
    double budget = 0.0;
    
    // Utility functions
    
    
    
    double CalculateMonthlyAverage();
   

    // New feature functions
    void SetCategoryBudget();
    void ShowBudgetAlert();
    void ExportToCSV();
    void ImportFromCSV();
    void ShowGoalsWindow();

    // Animation and visual effects
    void StartBalanceAnimation();
    void UpdateAnimation();
    //static void CALLBACK TimerProc(HWND hwnd, UINT msg, UINT_PTR id, DWORD time); commented out for now

    HWND hwnd = nullptr;
    HWND inputAmount = nullptr;
    HWND inputBudget = nullptr;
    HWND inputDescription = nullptr;
    HWND balanceLabel = nullptr;
    HWND budgetLabel = nullptr;
    HWND categoryCombo = nullptr;
    HWND progressLabel = nullptr;

    // Enhanced data
    
    double animatedBalance = 0.0;
    std::vector<Transaction> transactions;
    

    // Visual elements
    HBRUSH hBackground = nullptr;
    std::wstring dataFilePath;
    UINT_PTR animationTimer = 0;
    bool animationActive = false;

    // Colors for enhanced UI
    static const COLORREF CYAN_COLOR = RGB(0, 255, 255);
    static const COLORREF DARK_CYAN = RGB(0, 128, 128);
    static const COLORREF GREEN_COLOR = RGB(0, 255, 0);
    static const COLORREF RED_COLOR = RGB(255, 0, 0);
    static const COLORREF YELLOW_COLOR = RGB(255, 255, 0);
};