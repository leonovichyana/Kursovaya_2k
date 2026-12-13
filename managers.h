#pragma once
#include "Models.h"
#include <vector>
#include <string>

class UserManager {
private:
    std::string dbPath;
    std::vector<User> users;

public:
    explicit UserManager(const std::string& path = USERS_DB);
    bool loadUsers();
    bool saveUsers() const;
    const User* authenticate(const std::string& login, const std::string& password) const;
    const std::vector<User>& getAllUsers() const;

    bool addUser(const std::string& login, const std::string& password, int role, std::string& errorMsg);
    bool editUser(size_t index, const std::string& newPass, int newRole, const std::string& currentAdmin, std::string& errorMsg);
    bool deleteUser(size_t index, const std::string& currentAdmin, std::string& errorMsg);
};

class ToyDatabaseManager {
private:
    std::string dbPath;
    bool dbOpened;
    std::vector<Toy> toys;
    bool commitChanges() const;

public:
    explicit ToyDatabaseManager(const std::string& defaultPath = COMMON_DB);
    bool isDbOpened() const;
    std::string getCurrentDbPath() const;
    const std::vector<Toy>& getToys() const;

    bool openDatabase(const std::string& path);
    bool createDatabase(const std::string& path);
    bool deleteDatabase(const std::string& path);

    bool addToy(const Toy& toy);
    bool editToy(size_t index, const Toy& updatedToy);
    bool deleteToy(size_t index);
    void sortToys(int mode);

    std::vector<Toy> filterToys(const std::string& searchType, const std::string& query, int maxAge) const;
};