#include "models.h"
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <functional>
#include <locale>

using namespace std;

string hashPassword(const string& plainPassword) {
    size_t h = hash<string>{}(plainPassword);
    ostringstream oss;
    oss << hex << h;
    return oss.str();
}

string toLowerUtf8(const string& s) {
    string res = s;
    for (size_t i = 0; i < res.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(res[i]);
        if (c >= 'A' && c <= 'Z') {
            res[i] = static_cast<char>(c + 32);
        }
        else if (c == 0xD0 && i + 1 < res.size()) {
            unsigned char next = static_cast<unsigned char>(res[i + 1]);
            if (next >= 0x90 && next <= 0x9F) {
                res[i + 1] = static_cast<char>(next + 0x20);
            }
            else if (next >= 0xA0 && next <= 0xAF) {
                res[i] = static_cast<char>(0xD1);
                res[i + 1] = static_cast<char>(next - 0x20);
            }
            else if (next == 0x81) {
                res[i] = static_cast<char>(0xD1);
                res[i + 1] = static_cast<char>(0x91);
            }
            ++i;
        }
    }
    return res;
}

string escapeHtml(const string& data) {
    string buffer;
    buffer.reserve(data.size());
    for (char c : data) {
        switch (c) {
        case '&':  buffer.append("&amp;"); break;
        case '\"': buffer.append("&quot;"); break;
        case '\'': buffer.append("&#39;"); break;
        case '<':  buffer.append("&lt;"); break;
        case '>':  buffer.append("&gt;"); break;
        default:   buffer.push_back(c); break;
        }
    }
    return buffer;
}

string getDepartmentTitle(const string& dbPath) {
    if (dbPath == GIRLS_DB) return "Отдел игрушек для девочек";
    if (dbPath == BOYS_DB) return "Отдел игрушек для мальчиков";
    if (dbPath == COMMON_DB) return "Общий отдел игрушек";
    return dbPath;
}

User::User() : login(""), passwordHash(""), role(ROLE_USER) {}
User::User(const string& login, const string& passwordHash, int role)
    : login(login), passwordHash(passwordHash), role(role) {
}

string User::getLogin() const { return login; }
string User::getPasswordHash() const { return passwordHash; }
int User::getRole() const { return role; }
void User::setPasswordHash(const string& newHash) { passwordHash = newHash; }
void User::setRole(int newRole) { role = newRole; }
bool User::verifyPassword(const string& plainPassword) const { return passwordHash == hashPassword(plainPassword); }

string User::serialize() const {
    return login + ";" + passwordHash + ";" + to_string(role);
}

bool User::deserialize(const string& line, User& outUser) {
    stringstream ss(line);
    string l, h, rStr;
    if (!getline(ss, l, ';') || !getline(ss, h, ';') || !getline(ss, rStr, ';')) return false;
    if (l.empty() || h.empty()) return false;
    int r = 0;
    try { r = stoi(rStr); }
    catch (...) { return false; }
    if (r != ROLE_USER && r != ROLE_ADMIN) return false;
    outUser = User(l, h, r);
    return true;
}

Toy::Toy() : name(""), price(0.0), manufacturer(""), quantity(0), minAge(0) {}
Toy::Toy(const string& name, double price, const string& manufacturer, int quantity, int minAge)
    : name(name), price(price), manufacturer(manufacturer), quantity(quantity), minAge(minAge) {
}

string Toy::getName() const { return name; }
double Toy::getPrice() const { return price; }
string Toy::getManufacturer() const { return manufacturer; }
int Toy::getQuantity() const { return quantity; }
int Toy::getMinAge() const { return minAge; }

void Toy::setName(const string& val) { name = val; }
void Toy::setPrice(double val) { price = val; }
void Toy::setManufacturer(const string& val) { manufacturer = val; }
void Toy::setQuantity(int val) { quantity = val; }
void Toy::setMinAge(int val) { minAge = val; }

bool Toy::fitsAge(int age) const { return minAge <= age; }

string Toy::serialize() const {
    ostringstream oss;
    oss.imbue(locale::classic());
    oss << name << ";" << fixed << setprecision(2) << price << ";"
        << manufacturer << ";" << quantity << ";" << minAge;
    return oss.str();
}

bool Toy::deserialize(const string& line, Toy& outToy) {
    stringstream ss(line);
    string n, pStr, m, qStr, aStr;
    if (!getline(ss, n, ';') || !getline(ss, pStr, ';') ||
        !getline(ss, m, ';') || !getline(ss, qStr, ';') || !getline(ss, aStr, ';')) return false;
    try {
        replace(pStr.begin(), pStr.end(), ',', '.');
        stringstream priceStream(pStr);
        priceStream.imbue(locale::classic());
        double p = 0.0;
        if (!(priceStream >> p)) return false;
        int q = stoi(qStr);
        int a = stoi(aStr);
        if (n.empty() || m.empty() || p < 0.0 || q < 0 || a < 0) return false;
        outToy = Toy(n, p, m, q, a);
        return true;
    }
    catch (...) {
        return false;
    }
}