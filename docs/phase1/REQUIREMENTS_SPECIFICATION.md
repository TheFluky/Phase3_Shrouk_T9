# University Smart Campus Parking Management System
## Requirements Specification — Phase 1 baseline

**Version:** 1.0 · **Status:** analysis baseline · **Scope:** academic prototype

## 1. Introduction

The system centralizes campus vehicle registration, permit processing, parking availability, visitor access, gate decisions, violations, and reporting. It addresses the source Phase 1 concerns of scarce spaces, congestion, fragmented permit handling, and weak visibility into campus access. It is a prototype; physical barrier control, institutional identity, student-information, and payment services are simulated integration boundaries.

## 2. Scope

**In scope:** account/role management; vehicle records; applications and permit lifecycle; QR token validation; capacity and space allocation; visitor requests and day-limited access; entry/exit simulation; violations, explicit fine confirmation, appeals; notifications; administration; daily/monthly usage, income, and violation reports; audit trail.

**Out of scope:** manufacturing or maintaining barriers, cameras, sensors, or parking facilities; public-road traffic; the university finance ledger; real payment collection; production integration with SIS, SMS/email/push, QR scanning, ALPR, or gate hardware. Adapters and simulation endpoints demonstrate where integrations attach.

## 3. Stakeholders

| Stakeholder | Goals / system interaction |
|---|---|
| Student | Register vehicles, request permit, see availability/history, receive notices, pay/appeal fines |
| Faculty/staff | Manage vehicle and permit, find parking, see records and fines |
| Visitor | Submit host/vehicle request, receive temporary permit, check validity |
| Gate officer | Scan token, search by plate during scan failure, record entry/exit, override barrier |
| Enforcement officer/security | Verify permit and record violation with evidence |
| Parking manager | Configure quotas/spaces and review occupancy, permit, and violation trends |
| System administrator | Manage accounts/permissions/settings/zones, inspect audit events and reports |
| Appeals reviewer | Review evidence and record appeal decision |
| Student Information System | External enrollment-validation adapter; simulated in prototype |
| Notification gateway | External message-delivery adapter; simulated and audit logged |
| Traffic authorities | External policy stakeholders; no direct application account |

## 4. Glossary

| Term | Definition |
|---|---|
| Permit | Time-bounded authorization for one registered vehicle in a zone |
| QR token | Opaque random identifier represented as a QR payload; database holds the token, not a user-supplied SQL value |
| Zone | Group of capacity-limited parking spaces |
| Occupancy | Number of spaces currently marked occupied |
| Visitor permit | Temporary permit expiring at configured campus close on the visit date |
| RBAC | Role-based access control enforced by the C++ API |
| SIS | Student Information System; external enrollment source |
| Appeal | User request to review a recorded violation |
| Audit event | Append-only record of an authenticated action and timestamp |

## 5. Assumptions and constraints

1. A university member may have multiple registered vehicles, including at most one additional active vehicle; only one active permit per account is allowed.
2. A permit is valid only after approval and explicit payment confirmation. Payment is simulated, and credentials for banking/payment cards are never collected.
3. Visitor requests are approved by an authorized operator. Expiry is the configured campus close time in the configured IANA timezone on the visit date; default prototype setting is 23:59 local time pending campus policy confirmation.
4. Gate and occupancy are simulated by staff actions. One space can be occupied by at most one vehicle; allocation and status transition occur in a DB transaction.
5. QR values are random opaque tokens; expiry and status are checked server-side. A displayed token is a prototype stand-in for a rendered QR image.
6. Authentication uses a salted, slow password hash; sessions are opaque, expiring, server-side sessions. Real university SSO is outside scope.
7. The reported survey results and elicitation statements are attributed to the submitted Phase 1 document; no interviews or observations are claimed by this project.
8. All personal data is protected through authentication and access control. AES encryption at rest is a project assumption from Phase 1; the prototype relies on OS/database file protections unless an encryption-at-rest extension is configured, so it must not be represented as AES-encrypted.
9. The deployment target is a controlled academic demonstration. Production requires HTTPS, secrets provisioning, campus timezone/closing policy, backups, key rotation, and external integration review.

## 6. User requirements

| ID | User requirement |
|---|---|
| UR-01 | As a student/staff member, I can register with university identity and request/pay for a digital permit so I can park lawfully. |
| UR-02 | As a member, I can see current free-space counts by zone before driving there. |
| UR-03 | As a member, I can manage my primary and one additional vehicle while holding only one active permit. |
| UR-04 | As a permit holder, I can inspect permits, parking history, and unpaid fines. |
| UR-05 | As a host/visitor, I can request a temporary QR pass whose validity ends at campus close. |
| UR-06 | As a gate officer, I can scan a QR token and receive a valid/denied decision. |
| UR-07 | As an enforcement officer, I can check a plate and record a violation with evidence. |
| UR-08 | As a gate officer, I can search by plate and manually override a gate when scanning or safety requires it. |
| UR-09 | As an administrator, I can configure zone capacity, opening/peak settings, fees, and role permissions. |
| UR-10 | As an administrator/manager, I can generate daily/monthly usage, income, and violation reports. |
| UR-11 | As a user, I receive an in-app notice when a violation or permit decision affects me. |
| UR-12 | As an affected user, I can submit an appeal and see its decision. |

The source submission numbers UR-01–UR-08, UR-10, and UR-12–UR-14; this consolidated baseline renumbers user goals sequentially for traceability and does not attribute the new IDs to the original submission.

## 7. System requirements

### 7.1 Functional requirements

| ID | Requirement and acceptance criteria | Priority |
|---|---|---|
| FR-01 | The system shall register users, hash passwords, authenticate credentials, issue expiring sessions, and enforce role permissions on every protected API. Acceptance: correct credentials create a session; wrong credentials and unauthorized role/action are denied. | Must |
| FR-02 | A member shall add/edit/deactivate vehicles; the system shall limit member accounts to a primary plus one additional vehicle and prevent duplicate active plates. Acceptance: third vehicle and duplicate active plate are rejected. | Must |
| FR-03 | A member may apply for a permit; authorized staff approve/reject; only approved permits with explicit payment confirmation receive an opaque QR token. One active permit per user. Acceptance: unconfirmed payment issues no token and cannot deduct any balance. | Must |
| FR-04 | The system shall expose each zone's capacity, occupied/free count, and spaces and allocate/release spaces transactionally. Acceptance: counts remain within 0..capacity and concurrent attempts cannot allocate the same space. | Must |
| FR-05 | An authorized host/operator can request/approve visitor access; visitor permit validity ends at campus closing time on the visit date. Acceptance: valid same-day token passes; after closing it is rejected. | Must |
| FR-06 | A gate officer can verify QR token or plate; only active, paid, unexpired permit for the relevant zone permits entry. Entry/exit and manual override are recorded. Acceptance: invalid token denies entry and all decisions create gate transactions. | Must |
| FR-07 | An enforcement officer can record a violation against a vehicle with type, time, fine amount, and optional evidence; the user receives an in-app notification. Acceptance: unauthorized creation is denied and authorized creation records both violation and notification. | Must |
| FR-08 | Fine payment changes status only after explicit authenticated confirmation; user can create at most one appeal per violation and reviewer records accept/reject with history. Acceptance: cancellation leaves fine unpaid; unauthorized reviewer cannot decide. | Must |
| FR-09 | Administrators manage roles/settings/zones/fees/capacities and managers manage quota/spaces. Every mutation is permission checked and audit logged. Acceptance: non-admin mutation is denied; successful mutation creates an audit event. | Must |
| FR-10 | Authorized administrator/manager can generate daily/monthly occupancy, permits, visitor, violations, fine, and revenue reports. Acceptance: filters constrain results to requested date window and report generation is audited. | Must |

### 7.2 Non-functional requirements

| ID | Requirement | Verification target |
|---|---|---|
| NFR-01 Performance | Indexed QR/plate verification returns an access decision within the source target of 2–5 seconds on the demonstration host. | Timed API acceptance test; target <= 2 s locally, hard ceiling 5 s. |
| NFR-02 Security | Passwords are never stored in plaintext; protected routes enforce sessions and RBAC server-side; data access uses prepared statements. | Automated auth/RBAC tests and schema/code inspection. |
| NFR-03 Availability | API and web UI remain usable during normal campus hours; graceful errors are returned if DB or external adapters fail. | Restart/persistence and failure-path manual checks. |
| NFR-04 Usability | Responsive, role-aware navigation exposes core tasks with clear success/error feedback. | Manual desktop and mobile-width test checklist. |
| NFR-05 Integrity | Capacity changes and space allocation preserve database constraints and atomicity. | Transaction/concurrency integration tests. |
| NFR-06 Maintainability | MVC/service/repository boundaries, typed domain states, documented API/schema, and reproducible CMake build. | Architecture review and clean build. |

## 8. Traceability notes

The source Phase 1 FR1-FR10 are preserved by topic and mapped to FR-03, FR-04, FR-02, account views, FR-05, FR-06, FR-07, FR-06/manual operations, FR-09, and FR-10 respectively. Authentication and vehicle/account requirements were split into FR-01/02 for implementable coverage. The source's NFR1-NFR4 map to NFR-01 through NFR-04.
