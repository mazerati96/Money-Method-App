#include "FinancialAssistant.h"
#include <windows.h>
#include <wininet.h>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include "Transaction.h"

#pragma comment(lib, "wininet.lib")

std::wstring GenerateFinancialSummary(double balance, double budget, const std::vector<Transaction>& transactions) {
    double income = 0, expense = 0;
    for (const auto& tx : transactions) {
        if (tx.type == L"Income") income += tx.amount;
        else expense += tx.amount;
    }

    std::wstringstream ss;
    ss << L"🤖 AI Financial Summary:\n\n"
        << L"Balance: $" << std::fixed << std::setprecision(2) << balance << L"\n"
        << L"Budget: $" << budget << L"\n"
        << L"Total Income: $" << income << L"\n"
        << L"Total Expenses: $" << expense << L"\n";

    double remaining = budget - expense;
    ss << L"Remaining Budget: $" << remaining << L"\n";

    if (remaining < 0)
        ss << L"⚠️ You've exceeded your budget! Consider reducing discretionary spending.\n";
    else if (remaining < budget * 0.2)
        ss << L"📉 You're nearing your budget limit. Stay cautious.\n";
    else
        ss << L"✅ You're managing your budget well.\n";

    return ss.str();
}

std::wstring FetchOnlineFinancialTip() {
    HINTERNET hInternet = InternetOpenA("MoneyMethodApp", INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
    if (!hInternet) return L"Unable to connect to the internet.";

    HINTERNET hConnect = InternetOpenUrlA(
        hInternet,
        "https://gist.githubusercontent.com/mazerati96/3011a33704b98a4e0312180ae9789b21/raw/6eed1ad5e1e7d5a07de024f9a88bf8a373ab8792/tips.txt",
        NULL, 0, INTERNET_FLAG_RELOAD, 0
    );

    if (!hConnect) {
        InternetCloseHandle(hInternet);
        return L"Unable to fetch online tip.";
    }

    char buffer[1024];
    DWORD bytesRead;
    std::string result;

    while (InternetReadFile(hConnect, buffer, sizeof(buffer) - 1, &bytesRead) && bytesRead > 0) {
        buffer[bytesRead] = '\0';  // Null terminate
        result += buffer;
    }

    InternetCloseHandle(hConnect);
    InternetCloseHandle(hInternet);

    // Split tips by line
    std::istringstream stream(result);
    std::string line;
    std::vector<std::string> tips;
    while (std::getline(stream, line)) {
        if (!line.empty())
            tips.push_back(line);
    }

    if (tips.empty())
        return L"No tips available.";

    srand((unsigned int)time(NULL));
    std::string selected = tips[rand() % tips.size()];

    // Convert UTF-8 string to wide string for MessageBox
    int wlen = MultiByteToWideChar(CP_UTF8, 0, selected.c_str(), -1, NULL, 0);
    std::wstring wselected(wlen, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, selected.c_str(), -1, &wselected[0], wlen);

    return wselected;
}