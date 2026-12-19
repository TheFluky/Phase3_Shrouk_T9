# Technical Documentation

## Architecture

The application uses C++20, Crow, SQLite, nlohmann/json, and OpenSSL. Crow routes in `src/controllers/ApiController.cpp` form the HTTP controller layer. `ParkingService` implements application rules and role-sensitive operations. `DatabaseManager` owns the SQLite connection and schema setup, uses RAII and prepared statements, enables foreign keys/WAL, and seeds campus zones and spaces. `Security` implements PBKDF2-HMAC-SHA256 password hashes and hashed opaque session tokens. `frontend/` contains the Bootstrap 5 single-page UI; it calls the REST API and does not store authoritative records.

## Build and configuration

See the root `README.md` for MSVC/vcpkg setup. `vcpkg.json` declares Crow, SQLite3, nlohmann/json, OpenSSL, and GoogleTest. CMake configures the `parking_server`, `parking_core`, and `parking_tests` targets. Environment variables:

| Variable | Default | Purpose |
|---|---|---|
| `PARKING_PORT` | `8080` | HTTP listen port |
| `PARKING_DB_PATH` | `database/campus_parking.db` | SQLite file |
| `PARKING_ADMIN_EMAIL` | `admin@campus.local` | First-run admin identity |
| `PARKING_ADMIN_PASSWORD` | random one-time password | First-run bootstrap password; configured password must be at least 12 characters |

The listener binds to `0.0.0.0` for local/demo use. The cookie is HttpOnly and SameSite=Lax; mutating API requests require a CSRF token tied to the session.

## Persistence and entities

Schema initialization is in `src/db/DatabaseManager.cpp`. Tables cover users/sessions, vehicles, zones/spaces, permit applications and permits, visitor requests, payments, gates and gate transactions, occupancy, violations, appeals/decision history, notifications, audit logs, quotas, and settings. Foreign keys, uniqueness constraints, indexes, prepared statements, and transactions enforce relationships and prevent duplicate active permits and double parking allocation. The database file is retained across server restarts.

## Main REST resources

The server exposes `/api/auth/*`, `/api/me`, `/api/zones`, `/api/vehicles`, `/api/permits`, `/api/visitors`, `/api/gate/*`, `/api/violations`, `/api/appeals`, `/api/notifications`, `/api/reports/*`, and `/api/admin/*`. Exact routes and access checks are defined in `src/controllers/ApiController.cpp`; business rules belong in `ParkingService`, not the browser.

## Security and limitations

Passwords are never stored in plaintext. Session identifiers are random, persisted as hashes, and expire after 12 hours. Server-side role checks, input validation, prepared SQL, CSRF checks, and audit records protect supported flows. This prototype does not encrypt SQLite data at rest even though Phase 1 records AES as a desired requirement. It uses a local simulated payment flow, in-app notices, manually supplied QR tokens, and simulated gate operations. Real SIS, payment gateway, scanners/ALPR, barriers, and outbound notification integrations are outside this prototype. Visitor close time is currently an assumed 23:59 UTC. A production deployment needs institutional policy, HTTPS/reverse-proxy configuration, key management, backup, monitoring, and security review.
