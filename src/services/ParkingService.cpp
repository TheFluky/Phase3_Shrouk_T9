#include "services/ParkingService.hpp"
#include "security/Security.hpp"
#include <algorithm>
#include <cctype>
#include <stdexcept>

using nlohmann::json;
namespace {
std::string columnText(sqlite3_stmt* statement, int column) {
  const auto* text = sqlite3_column_text(statement, column);
  return text ? reinterpret_cast<const char*>(text) : "";
}
std::string newId() { return Security::randomToken(16); }
void begin(DatabaseManager& database) { database.execute("BEGIN IMMEDIATE"); }
void commit(DatabaseManager& database) { database.execute("COMMIT"); }
void rollback(DatabaseManager& database) noexcept { try { database.execute("ROLLBACK"); } catch (...) {} }
void bindAudit(DatabaseManager& db, const std::string& user, const std::string& action, const std::string& type, const std::string& id, const std::string& details) {
  Statement s(db.handle(), "INSERT INTO audit_logs(user_id,action,entity_type,entity_id,details) VALUES(?,?,?,?,?)");
  s.bind(1,user); s.bind(2,action); s.bind(3,type); s.bind(4,id); s.bind(5,details); static_cast<void>(s.step());
}
std::string normalizedPlate(std::string plate) {
  plate.erase(std::remove_if(plate.begin(), plate.end(), [](unsigned char c){ return std::isspace(c) != 0; }), plate.end());
  std::transform(plate.begin(), plate.end(), plate.begin(), [](unsigned char c){ return static_cast<char>(std::toupper(c)); });
  if (plate.empty() || plate.size() > 16) throw std::invalid_argument("Enter a valid plate number");
  return plate;
}
}

LoginResult ParkingService::registerUser(const json& request) {
  const auto name = request.value("name", std::string{});
  const auto email = request.value("email", std::string{});
  const auto password = request.value("password", std::string{});
  const auto role = request.value("role", std::string{"Student"});
  const auto universityId = request.value("universityId", std::string{});
  if (name.empty() || email.find('@') == std::string::npos || password.size() < 12) throw std::invalid_argument("Name, valid email and a password of at least 12 characters are required");
  if (role != "Student" && role != "Faculty" && role != "Visitor") throw std::invalid_argument("Self-registration is limited to Student, Faculty or Visitor");
  if (role == "Student" && universityId.empty()) throw std::invalid_argument("Student university ID is required");
  std::lock_guard<std::recursive_mutex> lock(database_.mutex());
  if(!universityId.empty()){Statement duplicate(database_.handle(),"SELECT 1 FROM users WHERE university_id=? COLLATE NOCASE");duplicate.bind(1,universityId);if(duplicate.step())throw std::invalid_argument("That student or university ID is already registered");}
  const std::string userId = newId();
  Statement insert(database_.handle(), "INSERT INTO users(user_id,name,email,password_hash,role,university_id) VALUES(?,?,?,?,?,?)");
  insert.bind(1,userId); insert.bind(2,name); insert.bind(3,email); insert.bind(4,Security::hashPassword(password)); insert.bind(5,role); insert.bind(6,universityId); static_cast<void>(insert.step());
  bindAudit(database_, userId, "register", "user", userId, role);
  const auto session = login(email,password);
  return session;
}

LoginResult ParkingService::login(const std::string& email, const std::string& password) {
  std::lock_guard<std::recursive_mutex> lock(database_.mutex());
  Statement query(database_.handle(), "SELECT user_id,name,email,password_hash,role FROM users WHERE email=? COLLATE NOCASE AND active=1");
  query.bind(1,email);
  if (!query.step() || !Security::verifyPassword(password,columnText(query.get(),3))) throw std::runtime_error("Email or password is incorrect");
  Principal principal{columnText(query.get(),0),columnText(query.get(),1),columnText(query.get(),2),columnText(query.get(),4),{}};
  const std::string token = Security::randomToken(32);
  principal.csrfToken = Security::randomToken(24);
  Statement session(database_.handle(), "INSERT INTO sessions(token_hash,user_id,csrf_token,expires_at) VALUES(?,?,?,datetime('now','+12 hours'))");
  session.bind(1,Security::sha256Hex(token)); session.bind(2,principal.userId); session.bind(3,principal.csrfToken); static_cast<void>(session.step());
  bindAudit(database_,principal.userId,"login","session",Security::sha256Hex(token),"");
  return {principal,token};
}

Principal ParkingService::authenticate(const std::string& token) {
  if (token.empty()) throw std::runtime_error("Authentication required");
  std::lock_guard<std::recursive_mutex> lock(database_.mutex());
  Statement query(database_.handle(), "SELECT u.user_id,u.name,u.email,u.role,s.csrf_token FROM sessions s JOIN users u ON u.user_id=s.user_id WHERE s.token_hash=? AND s.expires_at>datetime('now') AND u.active=1");
  query.bind(1,Security::sha256Hex(token));
  if (!query.step()) throw std::runtime_error("Session expired or invalid");
  return {columnText(query.get(),0),columnText(query.get(),1),columnText(query.get(),2),columnText(query.get(),3),columnText(query.get(),4)};
}

void ParkingService::logout(const std::string& token) {
  std::lock_guard<std::recursive_mutex> lock(database_.mutex());
  Statement query(database_.handle(),"DELETE FROM sessions WHERE token_hash=?"); query.bind(1,Security::sha256Hex(token)); static_cast<void>(query.step());
}

json ParkingService::listZones() {
  std::lock_guard<std::recursive_mutex> lock(database_.mutex());
  Statement query(database_.handle(),"SELECT zone_id,name,capacity,occupied,fee,opens_at,closes_at,hourly_rate FROM zones ORDER BY name");
  json rows=json::array(); while(query.step()) rows.push_back({{"zoneId",columnText(query.get(),0)},{"name",columnText(query.get(),1)},{"capacity",sqlite3_column_int(query.get(),2)},{"occupied",sqlite3_column_int(query.get(),3)},{"available",sqlite3_column_int(query.get(),2)-sqlite3_column_int(query.get(),3)},{"fee",sqlite3_column_double(query.get(),4)},{"opensAt",columnText(query.get(),5)},{"closesAt",columnText(query.get(),6)},{"hourlyRate",sqlite3_column_double(query.get(),7)}}); return rows;
}

json ParkingService::listVehicles(const std::string& userId) {
  std::lock_guard<std::recursive_mutex> lock(database_.mutex());
  Statement q(database_.handle(),"SELECT vehicle_id,plate,make,model,color,active FROM vehicles WHERE user_id=? ORDER BY created_at DESC"); q.bind(1,userId);
  json rows=json::array(); while(q.step()) rows.push_back({{"vehicleId",columnText(q.get(),0)},{"plate",columnText(q.get(),1)},{"make",columnText(q.get(),2)},{"model",columnText(q.get(),3)},{"color",columnText(q.get(),4)},{"active",sqlite3_column_int(q.get(),5)==1}}); return rows;
}

json ParkingService::addVehicle(const std::string& userId, const json& request) {
  const auto plate=normalizedPlate(request.value("plate",std::string{})); const auto make=request.value("make",std::string{}); const auto model=request.value("model",std::string{}); const auto color=request.value("color",std::string{});
  std::lock_guard<std::recursive_mutex> lock(database_.mutex()); begin(database_);
  try {
    Statement count(database_.handle(),"SELECT count(*) FROM vehicles WHERE user_id=? AND active=1"); count.bind(1,userId); static_cast<void>(count.step());
    if(sqlite3_column_int(count.get(),0)>=2) throw std::invalid_argument("An account may have at most two active vehicles");
    const auto id=newId(); Statement ins(database_.handle(),"INSERT INTO vehicles(vehicle_id,user_id,plate,make,model,color) VALUES(?,?,?,?,?,?)"); ins.bind(1,id);ins.bind(2,userId);ins.bind(3,plate);ins.bind(4,make);ins.bind(5,model);ins.bind(6,color);static_cast<void>(ins.step());
    bindAudit(database_,userId,"vehicle.add","vehicle",id,plate); commit(database_); return {{"vehicleId",id},{"plate",plate}};
  } catch (...) { rollback(database_); throw; }
}

json ParkingService::listPermits(const std::string& userId) {
  std::lock_guard<std::recursive_mutex> lock(database_.mutex());
  Statement q(database_.handle(),"SELECT p.permit_id,p.qr_code,p.issue_date,p.expiry_date,p.status,p.is_paid,p.visitor,v.plate,z.name FROM permits p JOIN vehicles v ON v.vehicle_id=p.vehicle_id JOIN zones z ON z.zone_id=p.zone_id WHERE p.user_id=? ORDER BY p.created_at DESC"); q.bind(1,userId);
  json rows=json::array(); while(q.step()) rows.push_back({{"permitId",columnText(q.get(),0)},{"qrCode",columnText(q.get(),1)},{"issueDate",columnText(q.get(),2)},{"expiryDate",columnText(q.get(),3)},{"status",columnText(q.get(),4)},{"paid",sqlite3_column_int(q.get(),5)==1},{"visitor",sqlite3_column_int(q.get(),6)==1},{"plate",columnText(q.get(),7)},{"zone",columnText(q.get(),8)}}); return rows;
}

json ParkingService::applyPermit(const std::string& userId, const json& request) {
  const auto vehicle=request.value("vehicleId",std::string{}); const auto zone=request.value("zoneId",std::string{}); if(vehicle.empty()||zone.empty()) throw std::invalid_argument("Vehicle and parking zone are required");
  std::lock_guard<std::recursive_mutex> lock(database_.mutex()); const auto id=newId();
  Statement own(database_.handle(),"SELECT 1 FROM vehicles WHERE vehicle_id=? AND user_id=? AND active=1");own.bind(1,vehicle);own.bind(2,userId);if(!own.step())throw std::invalid_argument("Vehicle does not belong to this account");
  Statement permit(database_.handle(),"SELECT 1 FROM permits WHERE user_id=? AND vehicle_id=? AND status IN ('active','approved_unpaid') AND visitor=0");permit.bind(1,userId);permit.bind(2,vehicle);if(permit.step())throw std::invalid_argument("This vehicle already has an active permit or an approved permit awaiting payment");
  Statement pending(database_.handle(),"SELECT 1 FROM permit_applications WHERE user_id=? AND vehicle_id=? AND status='pending'");pending.bind(1,userId);pending.bind(2,vehicle);if(pending.step())throw std::invalid_argument("This vehicle already has a permit application awaiting review");
  Statement application(database_.handle(),"INSERT INTO permit_applications(application_id,user_id,vehicle_id,zone_id) VALUES(?,?,?,?)");application.bind(1,id);application.bind(2,userId);application.bind(3,vehicle);application.bind(4,zone);static_cast<void>(application.step());
  bindAudit(database_,userId,"permit.apply","permit_application",id,zone); return {{"applicationId",id},{"status","pending"}};
}

json ParkingService::reviewPermit(const std::string& reviewerId,const std::string& applicationId,bool approve,const std::string& reason) {
  std::lock_guard<std::recursive_mutex> lock(database_.mutex()); begin(database_);
  try {
    Statement q(database_.handle(),"SELECT user_id,vehicle_id,zone_id,status FROM permit_applications WHERE application_id=?");q.bind(1,applicationId);if(!q.step())throw std::invalid_argument("Permit application not found");if(columnText(q.get(),3)!="pending")throw std::invalid_argument("Application has already been reviewed");
    const auto user=columnText(q.get(),0),vehicle=columnText(q.get(),1),zone=columnText(q.get(),2);const auto status=approve?"approved":"rejected";
    Statement upd(database_.handle(),"UPDATE permit_applications SET status=?,reason=?,reviewed_by=?,reviewed_at=CURRENT_TIMESTAMP WHERE application_id=?");upd.bind(1,status);upd.bind(2,reason);upd.bind(3,reviewerId);upd.bind(4,applicationId);static_cast<void>(upd.step());
    std::string permitId,qrCode;bool transferred=false;
    if(approve){std::string expiry,oldVehicle;{Statement current(database_.handle(),"SELECT vehicle_id,expiry_date FROM permits WHERE user_id=? AND status='active' AND is_paid=1 AND visitor=0 AND datetime(expiry_date)>=datetime('now') LIMIT 1");current.bind(1,user);if(current.step()){oldVehicle=columnText(current.get(),0);expiry=columnText(current.get(),1);transferred=true;}}if(transferred){Statement occupied(database_.handle(),"SELECT 1 FROM occupancy WHERE vehicle_id=?");occupied.bind(1,oldVehicle);if(occupied.step())throw std::invalid_argument("The currently permitted car is still parked. Record its exit before switching permits.");Statement revoke(database_.handle(),"UPDATE permits SET status='revoked' WHERE user_id=? AND status='active' AND visitor=0");revoke.bind(1,user);static_cast<void>(revoke.step());}permitId=newId();if(transferred){qrCode=Security::randomToken(24);Statement ins(database_.handle(),"INSERT INTO permits(permit_id,qr_code,user_id,vehicle_id,zone_id,application_id,issue_date,expiry_date,status,is_paid) VALUES(?,?,?,?,?,?,date('now'),?,'active',1)");ins.bind(1,permitId);ins.bind(2,qrCode);ins.bind(3,user);ins.bind(4,vehicle);ins.bind(5,zone);ins.bind(6,applicationId);ins.bind(7,expiry);static_cast<void>(ins.step());}else{Statement ins(database_.handle(),"INSERT INTO permits(permit_id,user_id,vehicle_id,zone_id,application_id,issue_date,expiry_date,status,is_paid) VALUES(?,?,?,?,?,date('now'),date('now','+365 day'),'approved_unpaid',0)");ins.bind(1,permitId);ins.bind(2,user);ins.bind(3,vehicle);ins.bind(4,zone);ins.bind(5,applicationId);static_cast<void>(ins.step());}}
    Statement notice(database_.handle(),"INSERT INTO notifications(notification_id,user_id,message) VALUES(?,?,?)");notice.bind(1,newId());notice.bind(2,user);notice.bind(3,approve?(transferred?"Your vehicle switch was approved. Your existing paid permit was transferred; the new QR is ready without another payment.":"Your permit application was approved. Confirm payment to activate it."):"Your permit application was rejected: "+reason);static_cast<void>(notice.step());
    bindAudit(database_,reviewerId,"permit.review","permit_application",applicationId,status);commit(database_);return {{"applicationId",applicationId},{"status",status},{"permitId",permitId},{"transferred",transferred},{"qrCode",qrCode}};
  } catch(...) {rollback(database_);throw;}
}

json ParkingService::confirmPermitPayment(const std::string& userId,const std::string& permitId,bool confirmed) {
  if(!confirmed)return {{"status","cancelled"},{"message","No payment was taken; the permit remains inactive."}};
  std::lock_guard<std::recursive_mutex> lock(database_.mutex());begin(database_);
  try{
    Statement q(database_.handle(),"SELECT p.zone_id,z.fee,p.status FROM permits p JOIN zones z ON z.zone_id=p.zone_id WHERE p.permit_id=? AND p.user_id=?");q.bind(1,permitId);q.bind(2,userId);if(!q.step())throw std::invalid_argument("Permit not found");if(columnText(q.get(),2)!="approved_unpaid")throw std::invalid_argument("Permit is not awaiting payment");
    Statement deactivate(database_.handle(),"UPDATE permits SET status='revoked' WHERE user_id=? AND status='active' AND visitor=0 AND permit_id<>?");deactivate.bind(1,userId);deactivate.bind(2,permitId);static_cast<void>(deactivate.step());
    const auto qr=Security::randomToken(24);Statement payment(database_.handle(),"INSERT INTO payments(payment_id,user_id,permit_id,amount,payment_type,status,confirmed_at) VALUES(?,?,?,?,?,'confirmed',CURRENT_TIMESTAMP)");payment.bind(1,newId());payment.bind(2,userId);payment.bind(3,permitId);payment.bind(4,sqlite3_column_double(q.get(),1));payment.bind(5,"permit");static_cast<void>(payment.step());
    Statement upd(database_.handle(),"UPDATE permits SET status='active',is_paid=1,qr_code=? WHERE permit_id=?");upd.bind(1,qr);upd.bind(2,permitId);static_cast<void>(upd.step());
    Statement notice(database_.handle(),"INSERT INTO notifications(notification_id,user_id,message) VALUES(?,?,?)");notice.bind(1,newId());notice.bind(2,userId);notice.bind(3,"Permit payment confirmed. Your active QR token is ready.");static_cast<void>(notice.step());
    bindAudit(database_,userId,"permit.payment.confirm","permit",permitId,"explicit confirmation");commit(database_);return {{"status","active"},{"qrCode",qr}};
  }catch(...){rollback(database_);throw;}
}

json ParkingService::verifyQr(const std::string& qrCode) {
  std::lock_guard<std::recursive_mutex> lock(database_.mutex());Statement q(database_.handle(),"SELECT p.permit_id,p.user_id,p.vehicle_id,p.zone_id,p.expiry_date,v.plate,p.visitor FROM permits p JOIN vehicles v ON v.vehicle_id=p.vehicle_id WHERE p.qr_code=? AND p.status='active' AND p.is_paid=1 AND datetime(p.expiry_date)>=datetime('now')");q.bind(1,qrCode);if(!q.step())return {{"valid",false},{"reason","Unknown, unpaid, inactive or expired permit"}};return {{"valid",true},{"permitId",columnText(q.get(),0)},{"userId",columnText(q.get(),1)},{"vehicleId",columnText(q.get(),2)},{"zoneId",columnText(q.get(),3)},{"expiryDate",columnText(q.get(),4)},{"plate",columnText(q.get(),5)},{"visitor",sqlite3_column_int(q.get(),6)==1}};
}

json ParkingService::recordViolation(const std::string& officerId,const json& request) {
  const auto plate=normalizedPlate(request.value("plate",std::string{}));const auto type=request.value("type",std::string{});const auto amount=request.value("fineAmount",0.0);if(type.empty()||amount<0||amount>100000)throw std::invalid_argument("Violation type and valid fine amount are required");
  std::lock_guard<std::recursive_mutex> lock(database_.mutex());Statement owner(database_.handle(),"SELECT vehicle_id,user_id FROM vehicles WHERE plate=? AND active=1");owner.bind(1,plate);if(!owner.step())throw std::invalid_argument("Active vehicle not found");const auto vehicle=columnText(owner.get(),0),user=columnText(owner.get(),1),id=newId();
  Statement ins(database_.handle(),"INSERT INTO violations(violation_id,vehicle_id,officer_id,type,fine_amount,evidence_photo) VALUES(?,?,?,?,?,?)");ins.bind(1,id);ins.bind(2,vehicle);ins.bind(3,officerId);ins.bind(4,type);ins.bind(5,amount);ins.bind(6,request.value("evidencePhoto",std::string{}));static_cast<void>(ins.step());
  Statement notice(database_.handle(),"INSERT INTO notifications(notification_id,user_id,message) VALUES(?,?,?)");notice.bind(1,newId());notice.bind(2,user);notice.bind(3,"Parking violation recorded for "+plate+". Fine: "+std::to_string(amount));static_cast<void>(notice.step());bindAudit(database_,officerId,"violation.record","violation",id,plate);return {{"violationId",id},{"status","unpaid"}};
}

json ParkingService::payFine(const std::string& userId,const std::string& violationId,bool confirmed) {
  if(!confirmed)return {{"status","cancelled"},{"message","No payment was taken; the fine remains unpaid."}};
  std::lock_guard<std::recursive_mutex> lock(database_.mutex());begin(database_);try{
    Statement q(database_.handle(),"SELECT v.fine_amount,v.is_paid FROM violations v JOIN vehicles x ON x.vehicle_id=v.vehicle_id WHERE v.violation_id=? AND x.user_id=?");q.bind(1,violationId);q.bind(2,userId);if(!q.step())throw std::invalid_argument("Fine not found for this account");if(sqlite3_column_int(q.get(),1)==1)throw std::invalid_argument("Fine is already paid");
    Statement payment(database_.handle(),"INSERT INTO payments(payment_id,user_id,violation_id,amount,payment_type,status,confirmed_at) VALUES(?,?,?,?,?,'confirmed',CURRENT_TIMESTAMP)");payment.bind(1,newId());payment.bind(2,userId);payment.bind(3,violationId);payment.bind(4,sqlite3_column_double(q.get(),0));payment.bind(5,"fine");static_cast<void>(payment.step());
    Statement upd(database_.handle(),"UPDATE violations SET is_paid=1,status='paid' WHERE violation_id=?");upd.bind(1,violationId);static_cast<void>(upd.step());bindAudit(database_,userId,"fine.payment.confirm","violation",violationId,"explicit confirmation");commit(database_);return {{"status","paid"}};
  }catch(...){rollback(database_);throw;}
}

json ParkingService::submitAppeal(const std::string& userId,const std::string& violationId,const std::string& reason) {
  if(reason.empty()||reason.size()>2000)throw std::invalid_argument("Appeal reason is required (maximum 2000 characters)");std::lock_guard<std::recursive_mutex> lock(database_.mutex());
  Statement owner(database_.handle(),"SELECT 1 FROM violations v JOIN vehicles x ON x.vehicle_id=v.vehicle_id WHERE v.violation_id=? AND x.user_id=?");owner.bind(1,violationId);owner.bind(2,userId);if(!owner.step())throw std::invalid_argument("Violation not found for this account");const auto id=newId();Statement ins(database_.handle(),"INSERT INTO appeals(appeal_id,violation_id,user_id,reason,status) VALUES(?,?,?,?,'pending')");ins.bind(1,id);ins.bind(2,violationId);ins.bind(3,userId);ins.bind(4,reason);static_cast<void>(ins.step());bindAudit(database_,userId,"appeal.submit","appeal",id,violationId);return {{"appealId",id},{"status","pending"}};
}

json ParkingService::decideAppeal(const std::string& reviewerId,const std::string& appealId,bool accepted,const std::string& notes) {
  std::lock_guard<std::recursive_mutex> lock(database_.mutex());begin(database_);try{
    Statement q(database_.handle(),"SELECT user_id,status,violation_id FROM appeals WHERE appeal_id=?");q.bind(1,appealId);if(!q.step())throw std::invalid_argument("Appeal not found");if(columnText(q.get(),1)!="pending")throw std::invalid_argument("Appeal already decided");const auto user=columnText(q.get(),0),violation=columnText(q.get(),2);
    Statement decision(database_.handle(),"INSERT INTO appeal_decisions(decision_id,appeal_id,reviewer_id,accepted,notes) VALUES(?,?,?,?,?)");decision.bind(1,newId());decision.bind(2,appealId);decision.bind(3,reviewerId);decision.bind(4,accepted?1:0);decision.bind(5,notes);static_cast<void>(decision.step());
    Statement upd(database_.handle(),"UPDATE appeals SET status=? WHERE appeal_id=?");upd.bind(1,accepted?"accepted":"rejected");upd.bind(2,appealId);static_cast<void>(upd.step());if(accepted){Statement fine(database_.handle(),"UPDATE violations SET status='relief_due' WHERE violation_id=?");fine.bind(1,violation);static_cast<void>(fine.step());}
    Statement notice(database_.handle(),"INSERT INTO notifications(notification_id,user_id,message) VALUES(?,?,?)");notice.bind(1,newId());notice.bind(2,user);notice.bind(3,accepted?"Your appeal was accepted; fine relief is due.":"Your appeal was rejected.");static_cast<void>(notice.step());bindAudit(database_,reviewerId,"appeal.decide","appeal",appealId,accepted?"accepted":"rejected");commit(database_);return {{"appealId",appealId},{"status",accepted?"accepted":"rejected"}};
  }catch(...){rollback(database_);throw;}
}

json ParkingService::listNotifications(const std::string& userId) {
  std::lock_guard<std::recursive_mutex> lock(database_.mutex());Statement q(database_.handle(),"SELECT notification_id,message,sent_at,delivered FROM notifications WHERE user_id=? ORDER BY sent_at DESC LIMIT 100");q.bind(1,userId);json rows=json::array();while(q.step())rows.push_back({{"notificationId",columnText(q.get(),0)},{"message",columnText(q.get(),1)},{"sentAt",columnText(q.get(),2)},{"delivered",sqlite3_column_int(q.get(),3)==1}});return rows;
}

json ParkingService::generateReport(const std::string& type,const std::string& from,const std::string& to) {
  if(from.empty()||to.empty()||from>to)throw std::invalid_argument("Valid from/to dates are required");std::lock_guard<std::recursive_mutex> lock(database_.mutex());json result={{"type",type},{"from",from},{"to",to}};
  if(type=="occupancy"){Statement q(database_.handle(),"SELECT z.zone_id,z.name,z.capacity,z.occupied,COALESCE(sum(CASE WHEN g.direction='entry' THEN 1 ELSE 0 END),0),COALESCE(sum(CASE WHEN g.direction='exit' THEN 1 ELSE 0 END),0) FROM zones z LEFT JOIN gate_transactions g ON g.zone_id=z.zone_id AND date(g.occurred_at)>=date(?) AND date(g.occurred_at)<=date(?) GROUP BY z.zone_id ORDER BY z.name");q.bind(1,from);q.bind(2,to);json rows=json::array();while(q.step())rows.push_back({{"zoneId",columnText(q.get(),0)},{"zone",columnText(q.get(),1)},{"capacity",sqlite3_column_int(q.get(),2)},{"currentOccupied",sqlite3_column_int(q.get(),3)},{"available",sqlite3_column_int(q.get(),2)-sqlite3_column_int(q.get(),3)},{"entriesInPeriod",sqlite3_column_int(q.get(),4)},{"exitsInPeriod",sqlite3_column_int(q.get(),5)}});result["rows"]=rows;}
  else if(type=="violations"){Statement q(database_.handle(),"SELECT count(*),COALESCE(sum(fine_amount),0),COALESCE(sum(CASE WHEN is_paid=1 THEN fine_amount ELSE 0 END),0) FROM violations WHERE date(date)>=date(?) AND date(date)<=date(?)");q.bind(1,from);q.bind(2,to);static_cast<void>(q.step());result["rows"]={{"count",sqlite3_column_int(q.get(),0)},{"fines",sqlite3_column_double(q.get(),1)},{"paidRevenue",sqlite3_column_double(q.get(),2)}};}
  else if(type=="permits"){Statement q(database_.handle(),"SELECT count(*),COALESCE(sum(visitor),0) FROM permits WHERE date(created_at)>=date(?) AND date(created_at)<=date(?)");q.bind(1,from);q.bind(2,to);static_cast<void>(q.step());result["rows"]={{"count",sqlite3_column_int(q.get(),0)},{"visitorCount",sqlite3_column_int(q.get(),1)}};}
  else if(type=="visitors"){Statement q(database_.handle(),"SELECT count(*),sum(CASE WHEN status='approved' THEN 1 ELSE 0 END) FROM visitor_requests WHERE date(visit_date)>=date(?) AND date(visit_date)<=date(?)");q.bind(1,from);q.bind(2,to);static_cast<void>(q.step());result["rows"]={{"requests",sqlite3_column_int(q.get(),0)},{"approved",sqlite3_column_int(q.get(),1)}};}
  else if(type=="revenue"){Statement q(database_.handle(),"SELECT COALESCE(sum(amount),0),count(*) FROM payments WHERE status='confirmed' AND date(confirmed_at)>=date(?) AND date(confirmed_at)<=date(?)");q.bind(1,from);q.bind(2,to);static_cast<void>(q.step());result["rows"]={{"simulatedRevenue",sqlite3_column_double(q.get(),0)},{"confirmedPayments",sqlite3_column_int(q.get(),1)}};}
  else throw std::invalid_argument("Report type must be occupancy, violations, permits, visitors, or revenue");
  return result;
}

json ParkingService::setZone(const json& request) {
  const auto id=request.value("zoneId",newId());const auto name=request.value("name",std::string{});const int capacity=request.value("capacity",0);const auto fee=request.value("fee",0.0);const auto hourlyRate=request.value("hourlyRate",0.0);if(name.empty()||capacity<0||fee<0||hourlyRate<0)throw std::invalid_argument("Zone name, capacity, and prices must be nonnegative");std::lock_guard<std::recursive_mutex> lock(database_.mutex());
  Statement s(database_.handle(),"INSERT INTO zones(zone_id,name,capacity,fee,opens_at,closes_at,hourly_rate) VALUES(?,?,?,?,?,?,?) ON CONFLICT(zone_id) DO UPDATE SET name=excluded.name,capacity=excluded.capacity,fee=excluded.fee,hourly_rate=excluded.hourly_rate,opens_at=excluded.opens_at,closes_at=excluded.closes_at WHERE excluded.capacity>=zones.occupied");s.bind(1,id);s.bind(2,name);s.bind(3,capacity);s.bind(4,fee);s.bind(5,request.value("opensAt",std::string{"00:00"}));s.bind(6,request.value("closesAt",std::string{"23:59"}));s.bind(7,hourlyRate);static_cast<void>(s.step());if(sqlite3_changes(database_.handle())==0)throw std::invalid_argument("Capacity cannot be below current occupancy");
  Statement count(database_.handle(),"SELECT count(*) FROM spaces WHERE zone_id=?");count.bind(1,id);static_cast<void>(count.step());const int current=sqlite3_column_int(count.get(),0);
  if(current>capacity){for(int i=capacity;i<current;++i){Statement del(database_.handle(),"DELETE FROM spaces WHERE space_id=(SELECT space_id FROM spaces WHERE zone_id=? AND status='free' ORDER BY label DESC LIMIT 1)");del.bind(1,id);static_cast<void>(del.step());if(sqlite3_changes(database_.handle())!=1)throw std::invalid_argument("Capacity cannot be reduced while a space is occupied, reserved or out of service");}}
  else {for(int i=current;i<capacity;++i){const auto spaceId=id+"-"+std::to_string(i+1);Statement add(database_.handle(),"INSERT INTO spaces(space_id,zone_id,label) VALUES(?,?,?)");add.bind(1,spaceId);add.bind(2,id);add.bind(3,spaceId);static_cast<void>(add.step());}}
  return {{"zoneId",id},{"name",name},{"capacity",capacity},{"fee",fee},{"hourlyRate",hourlyRate}};
}

void ParkingService::audit(const std::string& userId,const std::string& action,const std::string& type,const std::string& id,const std::string& details){std::lock_guard<std::recursive_mutex> lock(database_.mutex());bindAudit(database_,userId,action,type,id,details);}
