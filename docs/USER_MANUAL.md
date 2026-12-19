# User Manual

## Start the system

Build the project from its root folder using the commands in `README.md`. Run `build\Release\parking_server.exe`, then browse to `http://localhost:8080`. The server console prints a one-time administrator password on the first launch unless `PARKING_ADMIN_EMAIL` and `PARKING_ADMIN_PASSWORD` were set first. Keep the console open while using the site. The SQLite database persists at `database/campus_parking.db` by default.

## Create an account and sign in

Use **Create account** for Student, Faculty, or Visitor access. Student accounts must provide a unique Student ID. An account can add up to two active vehicles. Sign in with the email and password; the menu and server permissions depend on the account role. The password field's eye button shows/hides typed text, and the field clears after successful sign-in or account creation. Use **Security** to change your password, then **Sign out** when finished.

## Member and visitor tasks

- Add or deactivate vehicles in **Vehicles**.
- In **Permits**, choose an eligible vehicle and zone and submit an application. A Parking Manager reviews applications. After approval, the member must explicitly confirm the simulated payment before a permit becomes active; the system then issues a QR token.
- **Parking** shows zone capacity and current occupancy.
- Students and Faculty can request a free sponsored guest pass by entering the guest's name and different car plate. Visitors cannot create guest passes; they request a permit for their own registered vehicle. A Parking Manager or System Administrator reviews either request. Approval activates the pass and shows its QR in **My Permits**. Sponsored guest passes are free. A Visitor self-request pass is charged using the zone hourly rate on exit (whole hours, one-hour minimum); the due charge appears in **My Permits** for payment confirmation. Passes currently expire at 23:59 UTC on the selected day.
- For a fine, the vehicle owner may explicitly confirm simulated payment or submit an appeal. A reviewer records the appeal decision and history.

## Staff tasks

- **Gate Officer:** click **Open browser camera** and allow the browser permission prompt to scan a permit QR (use current Chrome/Edge at `http://localhost:8080`), or enter its token/plate. Record entry and exit and use manual override only with a reason. Visitor self-request charges are calculated on exit; the exit still releases the space.
- **Enforcement Officer:** record a violation and its fine. The owner receives an in-app notice.
- **Parking Manager:** review permit and visitor requests, and view authorized reports.
- **Appeals Reviewer:** decide submitted appeals and record a reason.
- **System Administrator:** search users by name/email/Student ID and vehicles by plate/owner/Student ID; create, change the role of, deactivate, or delete users; reactivate, deactivate, or delete vehicles; edit zone name, capacity, permit fee, and hourly rate; inspect audit records; and use **Backup & Reset** to download or restore a backup, or clear campus data while keeping the current administrator account.

## Reports

Authorized staff can set a date range and review summary totals, charts, and a filtered detail table. Reports present selected fields instead of raw database rows.

Roles can be assigned by an administrator to an existing account. Role changes revoke that account's current sessions, so the user must sign in again.

## Scope notes

Payments, QR scanning, gate barriers, SIS checks, and outbound email/SMS/push delivery are simulated. Notices are available in the app. The prototype is for local demonstration, not public deployment; see `TECHNICAL_DOCUMENTATION.md` for security and integration limits.
