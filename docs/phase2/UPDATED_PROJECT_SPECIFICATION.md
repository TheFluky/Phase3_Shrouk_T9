# Updated Project Specification and Phase 2 Analysis

**Baseline:** Professor brief + reviewed Phase 1 submission + additional user master instruction.

# Phase 1 Requirements Specification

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


# Phase 2 Analysis, Modeling and Verification

# Phase 2 — Analysis, Modeling and Verification

## Modeling baseline

The existing editable class diagram in `deliverables/phase2/diagrams/Class_Diagram.drawio` is retained as the structural baseline. Implementation additions (HTTP routes, services, repositories, sessions, audit, gate transactions, payments) are implementation-layer classes and tables; the diagram describes the domain layer. Roles inherit from the abstract User. Zone composes spaces and aggregates gates. Permits reference one User, Vehicle, and Zone. Violations reference one Vehicle and one EnforcementOfficer; an Appeal is optional one-to-one with a Violation. External SIS and NotificationGateway remain dependencies.

## Detailed use cases

### UC-01 Register and authenticate

| Field | Specification |
|---|---|
| Actors | Student, Faculty, Visitor, staff roles |
| Preconditions | User has a valid email; registration role is allowed by policy |
| Postconditions | Password hash and user record persist; login creates an expiring opaque session |
| Main success | 1. User submits identity/email/password. 2. API validates fields and role. 3. API hashes password. 4. User record commits. 5. User logs in. 6. Session cookie and CSRF token are returned. |
| Alternative/exception | Duplicate email returns conflict; weak password/invalid role returns validation error; DB failure rolls back; wrong credentials return generic unauthorized. |

### UC-02 Add and manage vehicle

| Field | Specification |
|---|---|
| Actors | Student, Faculty |
| Preconditions | Authenticated member; fewer than two active vehicles |
| Postconditions | Vehicle is linked to the owner; deactivation preserves history |
| Main success | 1. Owner enters plate and descriptive fields. 2. API normalizes/validates plate. 3. API checks owner limit and uniqueness. 4. Vehicle is stored. 5. Owner sees updated list. |
| Alternative/exception | Duplicate active plate or third active vehicle is rejected; visitor/staff role without permission is denied; edit to another owner's vehicle is denied. |

### UC-03 Apply, approve, and pay for permit

| Field | Specification |
|---|---|
| Actors | Member, Parking Manager |
| Preconditions | Authenticated eligible owner with registered vehicle and available quota |
| Postconditions | Permit status is pending, rejected, or active/paid with QR token |
| Main success | 1. Member selects vehicle and zone. 2. API creates pending application. 3. Manager reviews and approves. 4. Member explicitly confirms simulated payment. 5. Transaction records payment, issues permit and opaque QR token, and logs action. |
| Alternative/exception | Ineligible enrollment, missing vehicle, unavailable quota, rejection, canceled payment, or existing active permit prevents issuance. Every failure preserves the prior state. |

### UC-04 Request visitor access

| Field | Specification |
|---|---|
| Actors | Visitor, host/member, Parking Manager |
| Preconditions | Visitor request includes visit date and vehicle; zone accepts visitors |
| Postconditions | Request is pending or approved; approved token expires at campus close on visit date |
| Main success | 1. Visitor supplies contact and plate. 2. Host/manager confirms request. 3. System creates visitor permit bound to vehicle/zone. 4. System sets close-time expiry and notifies host/visitor. |
| Alternative/exception | Capacity unavailable or request outside allowed window is denied; after expiry token is rejected; no actual external message is sent in prototype. |

### UC-05 Verify gate entry/exit and override

| Field | Specification |
|---|---|
| Actors | Gate Officer |
| Preconditions | Officer authenticated; gate configured; permit token or plate available |
| Postconditions | Gate transaction records decision and occupancy changes atomically |
| Main success | 1. Officer scans QR. 2. API checks token, payment, permit status, time, vehicle, and zone. 3. If valid and space is free, system marks space occupied and records entry. 4. At exit, system frees the assigned space and records exit. |
| Alternative/exception | Invalid/expired token, full zone, or mismatched plate denies access. On ALPR/QR failure, officer searches plate. Authorized safety override records actor, reason, and gate state; unauthorized override is denied. |

### UC-06 Record violation and notify

| Field | Specification |
|---|---|
| Actors | Enforcement Officer |
| Preconditions | Officer authenticated; vehicle exists; violation type/fine are configured |
| Postconditions | Violation and unpaid fine persist; notice is queued and audit event created |
| Main success | 1. Officer searches plate. 2. Officer enters violation and optional evidence reference. 3. API validates authorization and amount. 4. Transaction stores violation. 5. Notification service queues an in-app message. |
| Alternative/exception | Unknown plate or invalid fine is rejected; failed notification does not erase violation and is recorded for retry. |

### UC-07 Pay fine and appeal decision

| Field | Specification |
|---|---|
| Actors | Vehicle owner, Appeals Reviewer |
| Preconditions | Owner has unpaid fine; reviewer has reviewer role |
| Postconditions | Fine is paid only after explicit confirmation; appeal decision is retained |
| Main success | 1. Owner reviews violation details. 2. Owner confirms simulated payment. 3. API records payment and updates status. 4. Owner may submit one appeal with reason. 5. Reviewer checks evidence and decides accept/reject. 6. Decision, reviewer, and timestamp are stored and owner is notified. |
| Alternative/exception | Cancellation leaves unpaid state; duplicate appeal is rejected; non-reviewer cannot decide; accepted appeal marks fine void/refund-due in simulation, without silently changing user balance. |

### UC-08 Configure zones and generate reports

| Field | Specification |
|---|---|
| Actors | System Administrator, Parking Manager |
| Preconditions | Authenticated authorized administrator/manager |
| Postconditions | Setting changes and report metadata are audit logged |
| Main success | 1. Admin updates capacity, fee, schedule, peak-time, or role permissions. 2. API checks constraints and role. 3. Changes commit transactionally. 4. Authorized manager/admin selects report type/date window. 5. API returns aggregates and records report generation. |
| Alternative/exception | Capacity below occupied count is rejected; non-admin mutation denied; invalid date window rejected; empty report returns zero rows, not an error. |

## Acceptance test plan

| Test | Requirement | Preconditions / inputs | Expected result / acceptance criteria |
|---|---|---|---|
| AT-01 | FR-01 | Register valid member, login valid and invalid password | Hash stored; valid login gets session; invalid login denied; logout invalidates session |
| AT-02 | FR-02 | Add two valid plates then third; duplicate an active plate | First two persist; duplicate and third rejected; other user's record inaccessible |
| AT-03 | FR-03 | Apply, approve, cancel payment, then confirm payment | Canceled attempt issues no paid permit/token; confirmed approval issues exactly one active QR permit |
| AT-04 | FR-04 | Configure capacity 2; allocate two cars; attempt third and concurrent duplicate | Availability transitions 2→1→0; no negative count; same space never double-allocated |
| AT-05 | FR-05 | Visitor requested for today; verify before and after configured close | Before close valid; at/after close rejected; permit history remains |
| AT-06 | FR-06 | Gate officer verifies valid, expired, unknown QR and plate fallback; exit; override | Valid entry and exit update occupancy; invalid denied; fallback and override audit actor/reason |
| AT-07 | FR-07 | Officer records fine and evidence for registered vehicle | Violation persists; unpaid status remains; in-app notification is created; non-officer denied |
| AT-08 | FR-08 | Owner cancels/ confirms payment; submits appeal; reviewer/non-reviewer decides | Cancel leaves unpaid; confirmed payment updates once; one appeal; only reviewer decision persists and notifies |
| AT-09 | FR-09 | Admin updates zone/permissions; student attempts same mutation | Admin mutation succeeds and audit row exists; unauthorized request denied without DB change |
| AT-10 | FR-10 | Generate daily and monthly usage/revenue/violation reports | Aggregates use requested inclusive date window and match fixture data; report generation audit row exists |

## Diagram index

Editable Draw.io source and vector SVG files are under `deliverables/phase2/diagrams/`.

- Use case: all roles, core use cases, include/extend, and external systems.
- Class: supplied domain model updated to match requirements and implementation.
- Sequence: permit approval/payment, gate entry/exit, violation/payment/appeal, and visitor request/approval.
- Activity: permit, parking allocation, gate verification, and violation/appeal workflows.
- State: Permit, ParkingSpace, and Violation/Appeal lifecycle.

## Conflict resolution

Use **evidence-based prioritization with MoSCoW**: legal/security and core parking flows are Must; external integrations are simulated and Could because hardware and university finance are out of scope. The conflict log in `docs/PROJECT_REQUIREMENTS_AUDIT.md` records professor-vs-user additions, payment boundaries, research limits, and the decision basis. Unresolved campus closing-time/timezone policy is configurable rather than asserted as fact.


# Embedded UML Diagrams

## Use-case diagram: roles, system boundary and include/extend links.

![Use-case diagram: roles, system boundary and include/extend links.](deliverables/phase2/diagrams/Use_Cases.png)

## Class diagram: the 21 domain classes, C++-style attributes and operations, and associations.

![Class diagram: the 21 domain classes, C++-style attributes and operations, and associations.](deliverables/phase2/diagrams/Class_Diagram.png)

## Sequence diagram: permit application, review and explicit payment confirmation.

![Sequence diagram: permit application, review and explicit payment confirmation.](deliverables/phase2/diagrams/Sequence_Permit.png)

## Sequence diagram: gate verification, entry/exit and manual override.

![Sequence diagram: gate verification, entry/exit and manual override.](deliverables/phase2/diagrams/Sequence_Gate.png)

## Sequence diagram: violation notice, explicit payment and appeal decision.

![Sequence diagram: violation notice, explicit payment and appeal decision.](deliverables/phase2/diagrams/Sequence_Violation.png)

## Sequence diagram: visitor request, review, day-limited permit and notice.

![Sequence diagram: visitor request, review, day-limited permit and notice.](deliverables/phase2/diagrams/Sequence_Visitor.png)

## Activity diagram: permit eligibility, review and payment branches.

![Activity diagram: permit eligibility, review and payment branches.](deliverables/phase2/diagrams/Activity_Permit.png)

## Activity diagram: transactional parking allocation and rollback paths.

![Activity diagram: transactional parking allocation and rollback paths.](deliverables/phase2/diagrams/Activity_Parking.png)

## Activity diagram: violation, fine and appeal paths with fork/join notification.

![Activity diagram: violation, fine and appeal paths with fork/join notification.](deliverables/phase2/diagrams/Activity_Enforcement.png)

## Activity diagram: visitor request approval and rejection branches.

![Activity diagram: visitor request approval and rejection branches.](deliverables/phase2/diagrams/Activity_Visitor.png)

## State diagram: permit lifecycle.

![State diagram: permit lifecycle.](deliverables/phase2/diagrams/State_Permit.png)

## State diagram: parking-space lifecycle.

![State diagram: parking-space lifecycle.](deliverables/phase2/diagrams/State_Space.png)

## State diagram: violation and appeal lifecycle.

![State diagram: violation and appeal lifecycle.](deliverables/phase2/diagrams/State_Violation.png)
