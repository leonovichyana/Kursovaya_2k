#include "managers.h"
#include <fstream>
#include <algorithm>
#include <cstdio>

using namespace std;

UserManager::UserManager(const string& path) : dbPath(path) {}

bool UserManager::loadUsers() {
    users.clear();
    ifstream file(dbPath);
    if (!file.is_open()) {
        users.emplace_back("admin", hashPassword("admin123"), ROLE_ADMIN);
        return saveUsers();
    }
    string line;
    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        User u;
        if (User::deserialize(line, u)) users.push_back(u);
    }
    file.close();
    if (users.empty()) {
        users.emplace_back("admin", hashPassword("admin123"), ROLE_ADMIN);
        return saveUsers();
    }
    return true;
}

bool UserManager::saveUsers() const {
    ofstream file(dbPath, ios::trunc);
    if (!file.is_open()) return false;
    for (const auto& u : users) file << u.serialize() << "\n";
    return true;
}

const User* UserManager::authenticate(const string& login, const string& password) const {
    for (const auto& u : users) {
        if (u.getLogin() == login && u.verifyPassword(password)) return &u;
    }
    return nullptr;
}

const vector<User>& UserManager::getAllUsers() const { return users; }

bool UserManager::addUser(const string& login, const string& password, int role, string& errorMsg) {
    if (login.empty() || password.empty()) {
        errorMsg = "Логин и пароль не должны быть пустыми.";
        return false;
    }
    for (const auto& u : users) {
        if (u.getLogin() == login) {
            errorMsg = "Пользователь с таким логином уже существует.";
            return false;
        }
    }
    users.emplace_back(login, hashPassword(password), role == ROLE_ADMIN ? ROLE_ADMIN : ROLE_USER);
    return saveUsers();
}

bool UserManager::editUser(size_t index, const string& newPass, int newRole, const string& currentAdmin, string& errorMsg) {
    if (index >= users.size()) {
        errorMsg = "Запись не найдена.";
        return false;
    }
    if (users[index].getLogin() == currentAdmin && newRole != ROLE_ADMIN) {
        errorMsg = "Нельзя снять права администратора с текущей учётной записи.";
        return false;
    }
    if (!newPass.empty()) users[index].setPasswordHash(hashPassword(newPass));
    users[index].setRole(newRole == ROLE_ADMIN ? ROLE_ADMIN : ROLE_USER);
    return saveUsers();
}

bool UserManager::deleteUser(size_t index, const string& currentAdmin, string& errorMsg) {
    if (index >= users.size()) {
        errorMsg = "Запись не найдена.";
        return false;
    }
    if (users[index].getLogin() == currentAdmin) {
        errorMsg = "Нельзя удалить текущую учётную запись.";
        return false;
    }
    users.erase(users.begin() + static_cast<ptrdiff_t>(index));
    return saveUsers();
}

ToyDatabaseManager::ToyDatabaseManager(const string& defaultPath) : dbPath(defaultPath), dbOpened(false) {}

bool ToyDatabaseManager::isDbOpened() const { return dbOpened; }
string ToyDatabaseManager::getCurrentDbPath() const { return dbPath; }
const vector<Toy>& ToyDatabaseManager::getToys() const { return toys; }

bool ToyDatabaseManager::commitChanges() const {
    if (!dbOpened || dbPath.empty()) return false;
    ofstream out(dbPath, ios::trunc);
    if (!out.is_open()) return false;
    for (const auto& t : toys) out << t.serialize() << "\n";
    return true;
}

bool ToyDatabaseManager::openDatabase(const string& path) {
    ifstream in(path);
    if (!in.is_open()) return false;
    vector<Toy> loaded;
    string line;
    while (getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        Toy t;
        if (Toy::deserialize(line, t)) loaded.push_back(t);
    }
    toys = move(loaded);
    dbPath = path;
    dbOpened = true;
    return true;
}

bool ToyDatabaseManager::createDatabase(const string& path) {
    ofstream out(path, ios::trunc);
    if (!out.is_open()) return false;
    toys.clear();
    dbPath = path;
    dbOpened = true;
    return true;
}

bool ToyDatabaseManager::deleteDatabase(const string& path) {
    if (remove(path.c_str()) == 0) {
        if (dbPath == path) {
            toys.clear();
            dbOpened = false;
        }
        return true;
    }
    return false;
}

bool ToyDatabaseManager::addToy(const Toy& toy) {
    if (!dbOpened) return false;
    toys.push_back(toy);
    return commitChanges();
}

bool ToyDatabaseManager::editToy(size_t index, const Toy& updatedToy) {
    if (!dbOpened || index >= toys.size()) return false;
    toys[index] = updatedToy;
    return commitChanges();
}

bool ToyDatabaseManager::deleteToy(size_t index) {
    if (!dbOpened || index >= toys.size()) return false;
    toys.erase(toys.begin() + static_cast<ptrdiff_t>(index));
    return commitChanges();
}

void ToyDatabaseManager::sortToys(int mode) {
    if (!dbOpened || toys.empty()) return;
    switch (mode) {
    case 1:
        sort(toys.begin(), toys.end(), [](const Toy& a, const Toy& b) { return a.getName() < b.getName(); });
        break;
    case 2:
        sort(toys.begin(), toys.end(), [](const Toy& a, const Toy& b) { return a.getPrice() < b.getPrice(); });
        break;
    case 3:
        sort(toys.begin(), toys.end(), [](const Toy& a, const Toy& b) { return a.getQuantity() > b.getQuantity(); });
        break;
    case 4:
        sort(toys.begin(), toys.end(), [](const Toy& a, const Toy& b) { return a.getMinAge() < b.getMinAge(); });
        break;
    default:
        return;
    }
    commitChanges();
}

vector<Toy> ToyDatabaseManager::filterToys(const string& searchType, const string& query, int maxAge) const {
    vector<Toy> result;
    string lowQuery = toLowerUtf8(query);
    for (const auto& t : toys) {
        if (maxAge >= 0 && !t.fitsAge(maxAge)) continue;
        if (!lowQuery.empty()) {
            if (searchType == "name" && toLowerUtf8(t.getName()).find(lowQuery) == string::npos) continue;
            if (searchType == "manufacturer" && toLowerUtf8(t.getManufacturer()).find(lowQuery) == string::npos) continue;
            if (searchType == "age") {
                try {
                    if (t.getMinAge() != stoi(query)) continue;
                }
                catch (...) {
                    continue;
                }
            }
        }
        result.push_back(t);
    }
    return result;
}