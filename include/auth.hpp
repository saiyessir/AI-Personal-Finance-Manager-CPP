#pragma once
#include "database.hpp"
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <chrono>
class AuthManager {
public:
    explicit AuthManager(Database& db) : db_(db) {}
    bool registerUser(const std::string& username,const std::string& password);
    std::optional<std::string> login(const std::string& username,const std::string& password);
    std::optional<int> userForToken(const std::string& token);
    void logout(const std::string& token);
private:
    struct Session { int userId; std::chrono::steady_clock::time_point expires; };
    Database& db_;
    std::mutex mutex_;
    std::unordered_map<std::string,Session> sessions_;
};
