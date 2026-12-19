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
