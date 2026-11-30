#pragma once
#include <sqlite3.h>
#include <mutex>
#include <string>
#include <nlohmann/json.hpp>
class Database {
public:
    explicit Database(const std::string& path);
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    nlohmann::json allTransactions();
    nlohmann::json addTransaction(const nlohmann::json& item);
    bool deleteTransaction(int id);
    nlohmann::json summary();
private:
    sqlite3* db_{nullptr};
    std::mutex mutex_;
    void initialize();
};
