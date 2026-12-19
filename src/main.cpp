#include "controllers/ApiController.hpp"
#include "db/DatabaseManager.hpp"
#include <cstdlib>
#include <iostream>
#include <string>

int main() {
  try {
    const char* dbEnv = std::getenv("PARKING_DB_PATH");
    const std::string dbPath = dbEnv && *dbEnv ? dbEnv : "database/campus_parking.db";
    const char* portEnv = std::getenv("PARKING_PORT");
    int port = 8080;
    if (portEnv && *portEnv) {
      const int requested = std::stoi(portEnv);
      if (requested < 1 || requested > 65535) throw std::invalid_argument("PARKING_PORT must be between 1 and 65535");
      port = requested;
    }
    DatabaseManager database(dbPath);
    database.initialize();
    ensureBootstrapAdministrator(database);
    std::cout << "Campus Parking is listening on http://127.0.0.1:" << port << " (bound to 0.0.0.0)\n";
    std::cout << "SQLite database: " << database.path() << '\n';
    return runApiServer(database, port);
  } catch (const std::exception& error) {
    std::cerr << "Startup failed: " << error.what() << '\n';
    return 1;
  }
}
