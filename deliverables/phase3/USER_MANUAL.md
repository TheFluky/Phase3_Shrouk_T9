# User Manual

## Start the system

Build the project from its root folder using the commands in `README.md`. Run `build\Release\parking_server.exe`, then browse to `http://localhost:8080`. The server console prints a one-time administrator password on the first launch unless `PARKING_ADMIN_EMAIL` and `PARKING_ADMIN_PASSWORD` were set first. Keep the console open while using the site. The SQLite database persists at `database/campus_parking.db` by default.

## Create an account and sign in

Use **Create account** for Student, Faculty, or Visitor access. An account can add up to two active vehicles. Sign in with the email and password; the menu and server permissions depend on the account role. Use **Sign out** when finished.

## Member and visitor tasks

- Add or deactivate vehicles in **Vehicles**.
- In **Permits**, choose an eligible vehicle and zone and submit an application. A Parking Manager reviews applications. After approval, the member must explicitly confirm the simulated payment before a permit becomes active; the system then issues a QR token.
- **Parking** shows zone capacity and current occupancy.
- Visitors submit an access request with host, date, and zone; an authorized manager reviews it. The prototype currently expires visitor access at 23:59 UTC on the selected day.
- For a fine, the vehicle owner may explicitly confirm simulated payment or submit an appeal. A reviewer records the appeal decision and history.

## Staff tasks

- **Gate Officer:** validate a QR token or plate, record entry and exit, and use manual override only with a reason. Gate actions update occupancy and transaction history.
- **Enforcement Officer:** record a violation and its fine. The owner receives an in-app notice.
- **Parking Manager:** review permit and visitor requests, and view authorized reports.
- **Appeals Reviewer:** decide submitted appeals and record a reason.
- **System Administrator:** manage zones and user roles and inspect audit records.

Roles can be assigned by an administrator to an existing account. Role changes revoke that account's current sessions, so the user must sign in again.

## Scope notes

Payments, QR scanning, gate barriers, SIS checks, and outbound email/SMS/push delivery are simulated. Notices are available in the app. The prototype is for local demonstration, not public deployment; see `TECHNICAL_DOCUMENTATION.md` for security and integration limits.
