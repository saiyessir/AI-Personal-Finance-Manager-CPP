#pragma once
#include "database.hpp"
#include <nlohmann/json.hpp>
class FinanceService {
public:
    explicit FinanceService(Database& db) : db_(db) {}
    nlohmann::json transactions() { return db_.allTransactions(); }
    nlohmann::json create(const nlohmann::json& item);
    bool remove(int id) { return db_.deleteTransaction(id); }
    nlohmann::json insights();
private:
    Database& db_;
};
