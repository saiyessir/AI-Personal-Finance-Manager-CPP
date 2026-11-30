#pragma once
#include <sqlite3.h>
#include <mutex>
#include <string>
#include <optional>
#include <nlohmann/json.hpp>
class Database {
public:
    explicit Database(const std::string& path);
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    bool createUser(const std::string& username,const std::string& salt,const std::string& hash);
    std::optional<nlohmann::json> userCredentials(const std::string& username);
    nlohmann::json allTransactions(int userId);
    nlohmann::json addTransaction(int userId,const nlohmann::json& item);
    bool deleteTransaction(int userId,int id);
    nlohmann::json summary(int userId);
private:
    sqlite3* db_{nullptr};
    std::mutex mutex_;
    void initialize();
};
