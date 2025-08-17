#pragma once

#include <string>

struct Transaction {
    std::wstring type;        // "Income" or "Expense"
    double amount;
    std::wstring category;
    std::wstring date;
    std::wstring description;

    Transaction() : amount(0.0) {}
};