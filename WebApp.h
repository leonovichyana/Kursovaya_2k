#pragma once
#include "managers.h"
#include <string>
#include <mutex>

class WebApplication {
private:
    UserManager& userManager;
    ToyDatabaseManager& dbManager;
    std::mutex stateMutex;
    std::string currentLogin;
    int currentRole;
    bool authenticated;

    std::string renderLoginPage(const std::string& message = "") const;
    std::string renderDashboard(const std::string& message, const std::string& searchType, const std::string& query, int ageFilter, int editIndex = -1) const;

public:
    WebApplication(UserManager& users, ToyDatabaseManager& db);
    void run(int port = 8080);
};