# Testing Report

## Automated suite

The project contains GoogleTest cases in `tests/test_acceptance.cpp` for password hashing and registration/vehicle limits, Student ID uniqueness, permit review/payment, visitor QR eligibility, zone hourly rates, fine payment and appeal history, and the C++ domain role/composition model.

## Actual run

**Build:** The Release `parking_server` target rebuilt successfully with MSVC / Visual Studio 18 2026, including the updated API controller. JavaScript syntax validation passed with `node --check frontend/app.js`.

**GoogleTest:** Passed, 7/7 registered tests:

- `DomainModel.AbstractRoleInheritanceAndCompositionAreAvailable`
- `AuthenticationAcceptance.PasswordsAreHashedAndVehicleCountIsLimited`
- `AuthenticationAcceptance.StudentIdsCannotBeUsedByTwoAccounts`
- `PermitAcceptance.PaymentConfirmationIssuesOnlyOneActiveQrPermit`
- `VisitorAcceptance.ApprovedGuestPassGetsQrImmediatelyAlongsidePersonalPermit`
- `ZoneAcceptance.HourlyVisitorRateCanBeSetAndReadBack`
- `FineAcceptance.FineRequiresExplicitPaymentAndAppealHasReviewerHistory`

**Server startup:** Passed. The server initialized a temporary SQLite database and logged that it was listening on `0.0.0.0:8080`. An HTTP request from this managed environment was blocked by its socket permissions, so browser/API reachability could not be confirmed here.

Commands used for the latest verification:

```powershell
cmake --build build --target parking_server --config Release -- /m:1 /v:m
ctest --test-dir build -C Release --output-on-failure
node --check frontend/app.js
```

The test suite does not yet directly exercise authorization denials, gate entry/exit billing, transactional capacity races, visitor review through HTTP, reports, backup/restore, or each REST route. These remain manual/integration verification gaps; tests cover the new schema, unique student IDs, visitor QR eligibility, and zone pricing along with core workflows.
