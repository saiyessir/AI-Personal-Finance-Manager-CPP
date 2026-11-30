#pragma once
#include "database.hpp"
#include <nlohmann/json.hpp>
class FinanceService {
public:
    explicit FinanceService(Database& db) : db_(db) {}
    nlohmann::json transactions(int userId) { return db_.allTransactions(userId); }
    nlohmann::json create(int userId,const nlohmann::json& item);
    bool remove(int userId,int id) { return db_.deleteTransaction(userId,id); }
    nlohmann::json insights(int userId);
private:
    Database& db_;
};
