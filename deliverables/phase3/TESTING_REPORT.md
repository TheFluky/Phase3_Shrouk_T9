# Testing Report

## Automated suite

The project contains GoogleTest cases in `tests/test_acceptance.cpp` for password hashing and registration/vehicle limits, permit review and explicit payment confirmation, fine payment and appeal decision history, and the C++ domain role/composition model.

## Actual run

**Build:** Passed with MSVC 19.52.37032 / Visual Studio 18 2026 in Release mode. Crow server, shared core library, and GoogleTest executable compiled successfully after installing the `vcpkg.json` dependencies.

**GoogleTest:** Passed, 4/4 registered tests:

- `DomainModel.AbstractRoleInheritanceAndCompositionAreAvailable`
- `AuthenticationAcceptance.PasswordsAreHashedAndVehicleCountIsLimited`
- `PermitAcceptance.PaymentConfirmationIssuesOnlyOneActiveQrPermit`
- `FineAcceptance.FineRequiresExplicitPaymentAndAppealHasReviewerHistory`

**Server startup:** Passed. The server initialized a temporary SQLite database and logged that it was listening on `0.0.0.0:8080`. An HTTP request from this managed environment was blocked by its socket permissions, so browser/API reachability could not be confirmed here.

Commands used:

```powershell
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
```

The test suite does not yet directly exercise authorization denials, gate entry/exit, transactional capacity races, visitor review, reports, or each REST route. Those remain manual/integration verification gaps; the suite covers core auth, vehicles, permits, fine payment, appeals, and the domain model.
