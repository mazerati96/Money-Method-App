#pragma once
#include <string>
#include <vector>
#include "Transaction.h"
#include "TrackerWindow.h"  // Or whatever holds your Transaction struct

std::wstring GenerateFinancialSummary(double balance, double budget, const std::vector<Transaction>& transactions);
std::wstring FetchOnlineFinancialTip();  // From blog or site
