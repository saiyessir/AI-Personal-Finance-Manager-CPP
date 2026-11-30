#include "finance_service.hpp"
#include "classifier.hpp"
#include <map>
#include <cmath>
using nlohmann::json;
json FinanceService::create(const json& item) {
    json normalized = item;
    if (!normalized.contains("category") || normalized["category"].get<std::string>().empty())
        normalized["category"] = ExpenseClassifier::classify(normalized.at("description").get<std::string>());
    return db_.addTransaction(normalized);
}
json FinanceService::insights() {
    json tx = db_.allTransactions();
    json base = db_.summary();
    std::map<std::string,double> monthly;
    for (const auto& t : tx) {
        std::string month = t.at("date").get<std::string>().substr(0,7);
        if (t.at("type") == "expense") monthly[month] += t.at("amount").get<double>();
    }
    json history = json::array();
    double average = 0;
    for (const auto& [month,total] : monthly) { history.push_back({{"month",month},{"expenses",total}}); average += total; }
    if (!monthly.empty()) average /= monthly.size();
    average = std::round(average * 100.0) / 100.0;
    base["monthlyAverageExpense"] = average;
    base["forecastNextMonth"] = average;
    base["monthlyHistory"] = history;
    base["forecastMethod"] = "Historical monthly average (baseline; not a guarantee)";
    return base;
}
