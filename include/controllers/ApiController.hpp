#pragma once
#include "db/DatabaseManager.hpp"
#include "services/ParkingService.hpp"

int runApiServer(DatabaseManager& database, int port);
void ensureBootstrapAdministrator(DatabaseManager& database);
