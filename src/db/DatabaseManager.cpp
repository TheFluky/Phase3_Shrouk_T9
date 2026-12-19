#include "db/DatabaseManager.hpp"
#include <filesystem>
#include <vector>
#include <tuple>

DatabaseManager::DatabaseManager(const std::string& path) : path_(path) {
  const std::filesystem::path file(path_);
  if (file.has_parent_path() && path_ != ":memory:") {
    std::filesystem::create_directories(file.parent_path());
  }
  if (sqlite3_open_v2(path_.c_str(), &db_, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX, nullptr) != SQLITE_OK) {
    const std::string error = db_ ? sqlite3_errmsg(db_) : "SQLite allocation failed";
    if (db_) sqlite3_close(db_);
    db_ = nullptr;
    throw std::runtime_error("Unable to open SQLite database: " + error);
  }
  sqlite3_busy_timeout(db_, 5000);
}

DatabaseManager::~DatabaseManager() { if (db_) sqlite3_close(db_); }

void DatabaseManager::execute(const std::string& sql) {
  std::lock_guard<std::recursive_mutex> lock(mutex_);
  char* error = nullptr;
  if (sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &error) != SQLITE_OK) {
    const std::string message = error ? error : sqlite3_errmsg(db_);
    sqlite3_free(error);
    throw std::runtime_error(message);
  }
}

void DatabaseManager::initialize() {
  execute("PRAGMA foreign_keys=ON; PRAGMA journal_mode=WAL; PRAGMA synchronous=NORMAL;");
  execute(R"SQL(
    CREATE TABLE IF NOT EXISTS users(
      user_id TEXT PRIMARY KEY, name TEXT NOT NULL, email TEXT NOT NULL UNIQUE COLLATE NOCASE,
      password_hash TEXT NOT NULL, role TEXT NOT NULL CHECK(role IN ('Student','Faculty','Visitor','GateOfficer','EnforcementOfficer','ParkingManager','SystemAdministrator','AppealsReviewer')),
      university_id TEXT, active INTEGER NOT NULL DEFAULT 1, created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP);
    CREATE TABLE IF NOT EXISTS sessions(
      token_hash TEXT PRIMARY KEY, user_id TEXT NOT NULL REFERENCES users(user_id) ON DELETE CASCADE,
      csrf_token TEXT NOT NULL, expires_at TEXT NOT NULL, created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP);
    CREATE INDEX IF NOT EXISTS idx_sessions_user ON sessions(user_id);
    CREATE TABLE IF NOT EXISTS vehicles(
      vehicle_id TEXT PRIMARY KEY, user_id TEXT NOT NULL REFERENCES users(user_id), plate TEXT NOT NULL UNIQUE COLLATE NOCASE,
      make TEXT NOT NULL DEFAULT '', model TEXT NOT NULL DEFAULT '', color TEXT NOT NULL DEFAULT '', active INTEGER NOT NULL DEFAULT 1,
      created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP);
    CREATE INDEX IF NOT EXISTS idx_vehicles_user ON vehicles(user_id,active);
    CREATE TABLE IF NOT EXISTS zones(
      zone_id TEXT PRIMARY KEY, name TEXT NOT NULL UNIQUE, capacity INTEGER NOT NULL CHECK(capacity>=0),
      occupied INTEGER NOT NULL DEFAULT 0 CHECK(occupied>=0 AND occupied<=capacity), fee REAL NOT NULL DEFAULT 0 CHECK(fee>=0), hourly_rate REAL NOT NULL DEFAULT 0 CHECK(hourly_rate>=0),
      opens_at TEXT NOT NULL DEFAULT '00:00', closes_at TEXT NOT NULL DEFAULT '23:59', visitor_allowed INTEGER NOT NULL DEFAULT 1);
    CREATE TABLE IF NOT EXISTS spaces(
      space_id TEXT PRIMARY KEY, zone_id TEXT NOT NULL REFERENCES zones(zone_id), label TEXT NOT NULL,
      status TEXT NOT NULL DEFAULT 'free' CHECK(status IN ('free','reserved','occupied','out_of_service')),
      UNIQUE(zone_id,label));
    CREATE INDEX IF NOT EXISTS idx_spaces_zone_status ON spaces(zone_id,status);
    CREATE TABLE IF NOT EXISTS permit_applications(
      application_id TEXT PRIMARY KEY, user_id TEXT NOT NULL REFERENCES users(user_id), vehicle_id TEXT NOT NULL REFERENCES vehicles(vehicle_id),
      zone_id TEXT NOT NULL REFERENCES zones(zone_id), status TEXT NOT NULL DEFAULT 'pending' CHECK(status IN ('pending','approved','rejected')), reason TEXT,
      created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, reviewed_by TEXT REFERENCES users(user_id), reviewed_at TEXT);
    CREATE TABLE IF NOT EXISTS permits(
      permit_id TEXT PRIMARY KEY, qr_code TEXT UNIQUE, user_id TEXT NOT NULL REFERENCES users(user_id),
      vehicle_id TEXT NOT NULL REFERENCES vehicles(vehicle_id), zone_id TEXT NOT NULL REFERENCES zones(zone_id),
      application_id TEXT REFERENCES permit_applications(application_id), issue_date TEXT NOT NULL, expiry_date TEXT NOT NULL,
      status TEXT NOT NULL CHECK(status IN ('approved_unpaid','active','expired','revoked')), is_paid INTEGER NOT NULL DEFAULT 0, chargeable_visitor INTEGER NOT NULL DEFAULT 0,
      visitor INTEGER NOT NULL DEFAULT 0, hours INTEGER NOT NULL DEFAULT 0, created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP);
    CREATE UNIQUE INDEX IF NOT EXISTS idx_one_active_per_user ON permits(user_id) WHERE status='active';
    CREATE INDEX IF NOT EXISTS idx_permits_qr ON permits(qr_code,status,expiry_date);
    CREATE INDEX IF NOT EXISTS idx_permits_user ON permits(user_id,status);
    CREATE TABLE IF NOT EXISTS visitor_requests(
      request_id TEXT PRIMARY KEY, visitor_user_id TEXT NOT NULL REFERENCES users(user_id), host_user_id TEXT REFERENCES users(user_id),
      vehicle_id TEXT NOT NULL REFERENCES vehicles(vehicle_id), zone_id TEXT NOT NULL REFERENCES zones(zone_id), visit_date TEXT NOT NULL,
      status TEXT NOT NULL DEFAULT 'pending' CHECK(status IN ('pending','approved','rejected')), reason TEXT NOT NULL DEFAULT '',
      reviewed_by TEXT REFERENCES users(user_id), reviewed_at TEXT, permit_id TEXT REFERENCES permits(permit_id));
    CREATE INDEX IF NOT EXISTS idx_visitors_date ON visitor_requests(visit_date,status);
    CREATE TABLE IF NOT EXISTS payments(
      payment_id TEXT PRIMARY KEY, user_id TEXT NOT NULL REFERENCES users(user_id), permit_id TEXT REFERENCES permits(permit_id),
      violation_id TEXT REFERENCES violations(violation_id), amount REAL NOT NULL CHECK(amount>=0), payment_type TEXT NOT NULL CHECK(payment_type IN ('permit','fine')),
      status TEXT NOT NULL CHECK(status IN ('confirmed','cancelled')), confirmed_at TEXT);
    CREATE TABLE IF NOT EXISTS visitor_charges(
      charge_id TEXT PRIMARY KEY, permit_id TEXT NOT NULL REFERENCES permits(permit_id) ON DELETE CASCADE, vehicle_id TEXT NOT NULL REFERENCES vehicles(vehicle_id) ON DELETE CASCADE,
      user_id TEXT NOT NULL REFERENCES users(user_id) ON DELETE CASCADE, zone_id TEXT NOT NULL REFERENCES zones(zone_id) ON DELETE CASCADE, entered_at TEXT NOT NULL, exited_at TEXT NOT NULL,
      billed_hours INTEGER NOT NULL CHECK(billed_hours>0), hourly_rate REAL NOT NULL CHECK(hourly_rate>=0), amount REAL NOT NULL CHECK(amount>=0),
      status TEXT NOT NULL DEFAULT 'due' CHECK(status IN ('due','paid')), paid_at TEXT, created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP);
    CREATE INDEX IF NOT EXISTS idx_visitor_charges_user ON visitor_charges(user_id,status,created_at);
    CREATE TABLE IF NOT EXISTS gate_transactions(
      transaction_id TEXT PRIMARY KEY, gate_id TEXT NOT NULL, user_id TEXT REFERENCES users(user_id), vehicle_id TEXT REFERENCES vehicles(vehicle_id),
      zone_id TEXT REFERENCES zones(zone_id), direction TEXT NOT NULL CHECK(direction IN ('entry','exit','override')),
      decision TEXT NOT NULL, reason TEXT NOT NULL DEFAULT '', occurred_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP);
    CREATE INDEX IF NOT EXISTS idx_gate_zone_date ON gate_transactions(zone_id,occurred_at);
    CREATE TABLE IF NOT EXISTS occupancy(
      vehicle_id TEXT PRIMARY KEY REFERENCES vehicles(vehicle_id), space_id TEXT NOT NULL UNIQUE REFERENCES spaces(space_id),
      zone_id TEXT NOT NULL REFERENCES zones(zone_id), entered_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP);
    CREATE TABLE IF NOT EXISTS gates(gate_id TEXT PRIMARY KEY,zone_id TEXT NOT NULL REFERENCES zones(zone_id),is_open INTEGER NOT NULL DEFAULT 0);
    CREATE TABLE IF NOT EXISTS violations(
      violation_id TEXT PRIMARY KEY, vehicle_id TEXT NOT NULL REFERENCES vehicles(vehicle_id), officer_id TEXT NOT NULL REFERENCES users(user_id),
      type TEXT NOT NULL, date TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, fine_amount REAL NOT NULL CHECK(fine_amount>=0),
      is_paid INTEGER NOT NULL DEFAULT 0, status TEXT NOT NULL DEFAULT 'unpaid', evidence_photo TEXT);
    CREATE INDEX IF NOT EXISTS idx_violations_vehicle ON violations(vehicle_id,date);
    CREATE TABLE IF NOT EXISTS appeals(
      appeal_id TEXT PRIMARY KEY, violation_id TEXT NOT NULL UNIQUE REFERENCES violations(violation_id), user_id TEXT NOT NULL REFERENCES users(user_id),
      reason TEXT NOT NULL, status TEXT NOT NULL CHECK(status IN ('pending','accepted','rejected')), created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP);
    CREATE TABLE IF NOT EXISTS appeal_decisions(
      decision_id TEXT PRIMARY KEY, appeal_id TEXT NOT NULL REFERENCES appeals(appeal_id), reviewer_id TEXT NOT NULL REFERENCES users(user_id),
      accepted INTEGER NOT NULL, notes TEXT NOT NULL DEFAULT '', decided_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP);
    CREATE TABLE IF NOT EXISTS notifications(
      notification_id TEXT PRIMARY KEY, user_id TEXT NOT NULL REFERENCES users(user_id), message TEXT NOT NULL,
      sent_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, delivered INTEGER NOT NULL DEFAULT 0);
    CREATE TABLE IF NOT EXISTS audit_logs(
      audit_id INTEGER PRIMARY KEY AUTOINCREMENT, user_id TEXT REFERENCES users(user_id), action TEXT NOT NULL,
      entity_type TEXT NOT NULL, entity_id TEXT NOT NULL DEFAULT '', details TEXT NOT NULL DEFAULT '', occurred_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP);
    CREATE INDEX IF NOT EXISTS idx_audit_date ON audit_logs(occurred_at);
    CREATE TABLE IF NOT EXISTS quotas(zone_id TEXT NOT NULL REFERENCES zones(zone_id), role TEXT NOT NULL, quota INTEGER NOT NULL CHECK(quota>=0), PRIMARY KEY(zone_id,role));
    CREATE TABLE IF NOT EXISTS settings(setting TEXT PRIMARY KEY, value TEXT NOT NULL);
  )SQL");
  {bool hasHourlyRate=false;Statement columns(db_,"PRAGMA table_info(zones)");while(columns.step()){const auto* name=sqlite3_column_text(columns.get(),1);if(name&&std::string(reinterpret_cast<const char*>(name))=="hourly_rate")hasHourlyRate=true;}if(!hasHourlyRate)execute("ALTER TABLE zones ADD COLUMN hourly_rate REAL NOT NULL DEFAULT 0 CHECK(hourly_rate>=0)");}
  {bool hasChargeableVisitor=false;Statement columns(db_,"PRAGMA table_info(permits)");while(columns.step()){const auto* name=sqlite3_column_text(columns.get(),1);if(name&&std::string(reinterpret_cast<const char*>(name))=="chargeable_visitor")hasChargeableVisitor=true;}if(!hasChargeableVisitor)execute("ALTER TABLE permits ADD COLUMN chargeable_visitor INTEGER NOT NULL DEFAULT 0");}
  execute("CREATE UNIQUE INDEX IF NOT EXISTS idx_unique_university_id ON users(university_id COLLATE NOCASE) WHERE university_id IS NOT NULL AND trim(university_id)<>'';");
  execute("DROP INDEX IF EXISTS idx_one_active_per_user; CREATE UNIQUE INDEX idx_one_active_per_user ON permits(user_id) WHERE status='active' AND visitor=0; UPDATE permits SET status='active',is_paid=1,qr_code=lower(hex(randomblob(24))) WHERE visitor=1 AND status='approved_unpaid' AND qr_code IS NULL;");
  execute("INSERT OR IGNORE INTO zones(zone_id,name,capacity,occupied,fee) VALUES('north','North Campus',80,0,25.00),('central','Central Campus',45,0,35.00); INSERT OR IGNORE INTO settings(setting,value) VALUES('campus_close','23:59'),('campus_timezone','UTC');");
  std::vector<std::tuple<std::string,int,int>> seedZones;
  {
    Statement zones(db_, "SELECT z.zone_id,z.capacity,(SELECT count(*) FROM spaces s WHERE s.zone_id=z.zone_id) FROM zones z");
    while (zones.step()) seedZones.emplace_back(reinterpret_cast<const char*>(sqlite3_column_text(zones.get(),0)), sqlite3_column_int(zones.get(),1), sqlite3_column_int(zones.get(),2));
  }
  for (const auto& [zoneId,capacity,current] : seedZones) {
    for (int i=current; i<capacity; ++i) {
      const std::string label = zoneId + "-" + std::to_string(i+1);
      Statement space(db_, "INSERT OR IGNORE INTO spaces(space_id,zone_id,label) VALUES(?,?,?)");
      space.bind(1, label); space.bind(2, zoneId); space.bind(3, label); static_cast<void>(space.step());
    }
  }
}

Statement::Statement(sqlite3* db, const char* sql) {
  if (sqlite3_prepare_v2(db, sql, -1, &statement_, nullptr) != SQLITE_OK) throw std::runtime_error(sqlite3_errmsg(db));
}
Statement::~Statement() { if (statement_) sqlite3_finalize(statement_); }
void Statement::bind(int index, const std::string& value) { if (sqlite3_bind_text(statement_, index, value.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK) throw std::runtime_error("SQLite text bind failed"); }
void Statement::bind(int index, int value) { if (sqlite3_bind_int(statement_, index, value) != SQLITE_OK) throw std::runtime_error("SQLite integer bind failed"); }
void Statement::bind(int index, double value) { if (sqlite3_bind_double(statement_, index, value) != SQLITE_OK) throw std::runtime_error("SQLite numeric bind failed"); }
bool Statement::step() { const int result = sqlite3_step(statement_); if (result == SQLITE_ROW) return true; if (result == SQLITE_DONE) return false; throw std::runtime_error(sqlite3_errmsg(sqlite3_db_handle(statement_))); }
