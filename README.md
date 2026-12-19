# Campus Parking Management System

Responsive campus parking web application with a **C++20 Crow REST API**, SQLite persistence, nlohmann/json, OpenSSL PBKDF2 password hashing, and a Bootstrap 5 frontend. The app binds to `0.0.0.0` on port `8080` by default. The database is created at `database/campus_parking.db` and seeded with North and Central Campus zones and capacity-matched spaces.

## Build on Windows (MSVC + vcpkg)

Install Visual Studio 2022/2026 with Desktop development with C++, CMake 3.24+, Git, and vcpkg. From the project root, configure with your actual vcpkg directory. Manifest mode installs Crow, nlohmann/json, SQLite3, OpenSSL and GoogleTest:

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_TOOLCHAIN_FILE="C:\tools\vcpkg\scripts\buildsystems\vcpkg.cmake" `
  -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

If your vcpkg installation is elsewhere, replace `C:\tools\vcpkg` in that command with its real path. On Linux/macOS, install the same packages through vcpkg or CMake package config files, then configure and build normally.

## Run

```powershell
.\build\Release\parking_server.exe
```

Open [http://localhost:8080](http://localhost:8080). The first launch creates one administrator and prints a one-time password to the server console. Set `PARKING_ADMIN_EMAIL` and `PARKING_ADMIN_PASSWORD` before first launch to provision a chosen admin identity (password must be at least 12 characters). Set `PARKING_PORT` and `PARKING_DB_PATH` to change the listener port and DB path.

For local development, the cookie is HttpOnly and SameSite=Lax, and mutating requests require a session CSRF token. Behind HTTPS, configure the reverse proxy and set a Secure cookie in deployment configuration before public deployment. Do not expose the HTTP demonstration server directly to the public internet.

## Implemented workflows

- Register Student, Faculty, or Visitor accounts; sign in/out; password hashes use salted PBKDF2-HMAC-SHA256; sessions are opaque, server-side and expire after 12 hours.
- Student accounts require a unique university ID (case-insensitive).
- Add/deactivate vehicles (up to two active per member), apply for permits, approve/reject as Parking Manager, and explicitly confirm simulated payment to activate a permit and receive an opaque QR token.
- View live zone counts, request a free sponsored guest pass with the guest's name and different plate, or let a Visitor request an approved permit for their own registered vehicle. Sponsored Student/Faculty passes are free; Visitor self-request passes are charged using the zone's configurable hourly rate on exit (whole hours, one-hour minimum). Due charges appear in My Permits for confirmation.
- Gate Officer validates QR or plate, records entry/exit, allocates/releases a space transactionally, and records a manual barrier override with a reason.
- Enforcement Officer records violations and in-app notices; vehicle owners explicitly confirm simulated payment or submit an appeal; Appeals Reviewer records decisions.
- System Administrator configures zones, assigns user roles (existing sessions are revoked), reviews audit logs; authorized manager/admin can generate occupancy, permit, and violation/revenue reports.

The interface renders permit QR codes and gate staff can scan them with a camera where the browser supports `BarcodeDetector`; plate/token entry remains available as a fallback. Change your password in **Security**. Administrators can create/deactivate/delete users, reactivate/deactivate/delete vehicles, manage zones, reset campus records while preserving their own account, and export/import SQLite backups from **Backup & Reset**. Reports show date-filtered summaries, charts, and readable detail tables. Camera capture, payments, push/email/SMS, SIS, ALPR, and physical barriers remain simulated or out of scope. The app stores no plaintext passwords or payment credentials. The Phase 1 PDF assumes AES protection of personal/payment data; this prototype does **not** implement encryption at rest, so use filesystem/OS protection and do not treat it as production-ready. Campus timezone is currently UTC with 23:59 closing default and should be set to institutional policy.

## Project layout

- `src/` and `include/`: C++ web server, services, security, and SQLite model infrastructure.
- `frontend/`: responsive HTML/CSS/JavaScript views served by Crow; all data actions call the C++ API.
- `tests/`: GoogleTest acceptance tests.
- `docs/`: requirements audit, traceability, phase reports, [user manual](docs/USER_MANUAL.md), [technical documentation](docs/TECHNICAL_DOCUMENTATION.md), [testing report](docs/TESTING_REPORT.md), Git instructions, and implementation checklist.
- `deliverables/phase2/diagrams/`: editable Draw.io sources and SVG exports.
- `deliverables/phase1/`: generated requirements documents (PDF and editable DOCX).

The professor's rubric and user's additional master instruction are reconciled in [the requirements audit](docs/PROJECT_REQUIREMENTS_AUDIT.md). See [Phase 2 analysis and test plan](docs/phase2/ANALYSIS_AND_TEST_PLAN.md) for UC and AT traceability.
