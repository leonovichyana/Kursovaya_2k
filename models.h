#pragma once
#include <string>

const std::string USERS_DB = "users_db.dat";
const std::string GIRLS_DB = "girls_toys.dat";
const std::string BOYS_DB = "boys_toys.dat";
const std::string COMMON_DB = "common_toys.dat";
const int ROLE_USER = 0;
const int ROLE_ADMIN = 1;

std::string hashPassword(const std::string& plainPassword);
std::string toLowerUtf8(const std::string& s);
std::string escapeHtml(const std::string& data);
std::string getDepartmentTitle(const std::string& dbPath);

class User {
private:
    std::string login;
    std::string passwordHash;
    int role;

public:
    User();
    User(const std::string& login, const std::string& passwordHash, int role);

    std::string getLogin() const;
    std::string getPasswordHash() const;
    int getRole() const;

    void setPasswordHash(const std::string& newHash);
    void setRole(int newRole);
    bool verifyPassword(const std::string& plainPassword) const;

    std::string serialize() const;
    static bool deserialize(const std::string& line, User& outUser);
};

class Toy {
private:
    std::string name;
    double price;
    std::string manufacturer;
    int quantity;
    int minAge;

public:
    Toy();
    Toy(const std::string& name, double price, const std::string& manufacturer, int quantity, int minAge);

    std::string getName() const;
    double getPrice() const;
    std::string getManufacturer() const;
    int getQuantity() const;
    int getMinAge() const;

    void setName(const std::string& val);
    void setPrice(double val);
    void setManufacturer(const std::string& val);
    void setQuantity(int val);
    void setMinAge(int val);

    bool fitsAge(int age) const;
    std::string serialize() const;
    static bool deserialize(const std::string& line, Toy& outToy);
};