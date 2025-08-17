#pragma once

#include <windows.h>

// Declare the Pie Chart Window Procedure
LRESULT CALLBACK PieChartWindowProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK TransactionHistoryProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);