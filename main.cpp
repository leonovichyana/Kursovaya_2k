#include "WebApp.h"
#include <iostream>

using namespace std;

int main() {
    UserManager userManager(USERS_DB);
    if (!userManager.loadUsers()) {
        return 1;
    }

    ToyDatabaseManager dbManager(COMMON_DB);
    WebApplication app(userManager, dbManager);

    cout << "Server started: http://localhost:8080\n";
    app.run(8080);

    return 0;
}