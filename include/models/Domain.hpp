#pragma once
#include <algorithm>
#include <chrono>
#include <ctime>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class Permit; class VisitorPermit; class Violation; class Appeal; class ParkingZone; class Gate;
class Report; class User; class Vehicle; class ParkingSpace; class Notification;

class User {
 public:
  virtual ~User()=default;
  [[nodiscard]] virtual std::string roleName() const=0;
  [[nodiscard]] bool login() const { return active_ && !userId_.empty() && passwordHash_.rfind("pbkdf2_sha256$",0)==0; }
  void logout() noexcept { authenticated_=false; }
  [[nodiscard]] bool authenticated() const noexcept { return authenticated_; }
  void markAuthenticated(bool value) noexcept { authenticated_=value; }
  [[nodiscard]] const std::string& userId() const noexcept{return userId_;}
  [[nodiscard]] const std::string& name() const noexcept{return name_;}
  [[nodiscard]] const std::string& email() const noexcept{return email_;}
  [[nodiscard]] const std::string& passwordHash() const noexcept{return passwordHash_;}
  void setPasswordHash(std::string value){passwordHash_=std::move(value);}
  std::vector<std::shared_ptr<Vehicle>> vehicles;
  std::vector<std::shared_ptr<Permit>> permits;
  std::vector<std::shared_ptr<Notification>> notifications;
  std::vector<std::string> permissions;
 protected:
  User()=default;
 public:
  User(std::string id,std::string name,std::string email,std::string passwordHash):userId_(std::move(id)),name_(std::move(name)),email_(std::move(email)),passwordHash_(std::move(passwordHash)){}
 protected:
  bool active_=true;
 private:
  std::string userId_,name_,email_,passwordHash_;
  bool authenticated_=false;
};

class Student:public User {
 public: using User::User; [[nodiscard]] std::string roleName()const override{return "Student";}
  std::string studentId; Permit applyForPermit(); void payFine(Violation&); int viewAvailability()const; Appeal submitAppeal(Violation&);
};
class Faculty:public User {
 public: using User::User; [[nodiscard]] std::string roleName()const override{return "Faculty";}
  std::string staffId; Permit applyForPermit(); void payFine(Violation&); int viewAvailability()const; Appeal submitAppeal(Violation&);
};
class Visitor:public User {
 public: using User::User; [[nodiscard]] std::string roleName()const override{return "Visitor";}
  std::string visitDate; VisitorPermit requestVisitorPermit();
};
class EnforcementOfficer:public User {
 public: using User::User; [[nodiscard]] std::string roleName()const override{return "EnforcementOfficer";}
  std::string badgeNumber; bool checkPermit(const std::string& plate)const; Violation recordViolation(Violation&); std::vector<std::shared_ptr<Violation>> violations; std::vector<std::shared_ptr<Permit>> knownPermits;
};
class GateOfficer:public User {
 public: using User::User; [[nodiscard]] std::string roleName()const override{return "GateOfficer";}
  std::string badgeNumber; bool verifyPermit(const std::string& qrCode)const; void overrideGate(Gate&); std::vector<std::shared_ptr<Gate>> assignedGates; std::vector<std::string> activeQrCodes;
};
class SystemAdministrator:public User {
 public: using User::User; [[nodiscard]] std::string roleName()const override{return "SystemAdministrator";}
  void managePermissions(User&); void configureZone(ParkingZone&); Report generateReport(); std::vector<std::shared_ptr<Report>> reports;
};
class ParkingManager:public User {
 public: using User::User; [[nodiscard]] std::string roleName()const override{return "ParkingManager";}
  void allocateQuota(ParkingZone&); Report generateReport(); std::vector<std::shared_ptr<Report>> reports;
};
class AppealsReviewer:public User {
 public: using User::User; [[nodiscard]] std::string roleName()const override{return "AppealsReviewer";}
  void decideAppeal(Appeal&,bool accepted); std::vector<std::shared_ptr<Appeal>> appeals;
};

class Vehicle {
 public: std::string plateNumber,make,model,color,userId; bool active=true;
};
class ParkingSpace {
 public: std::string spaceNumber; bool isFree=true; std::string status="free";
};
class Gate {
 public: std::string gateId; bool isOpen=false; void open()noexcept{isOpen=true;} void close()noexcept{isOpen=false;}
};
class ParkingZone {
 public:
  std::string zoneId,name; int capacity=0,occupied=0; double fee=0.0;
  std::vector<std::unique_ptr<ParkingSpace>> spaces;
  std::vector<std::shared_ptr<Gate>> gates;
  int allocatedQuota=0;
  [[nodiscard]] int getAvailableSpaces()const noexcept{return capacity-occupied;}
};
class Permit {
 public:
  virtual ~Permit()=default;
  std::string permitId,qrCode,issueDate,expiryDate,userId;
  bool isPaid=false; std::shared_ptr<Vehicle> vehicle; std::shared_ptr<ParkingZone> zone;
  [[nodiscard]] virtual bool isValid()const noexcept{if(!isPaid||qrCode.empty()||expiryDate.empty())return false;const auto now=std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());std::tm tm{};
#ifdef _WIN32
  gmtime_s(&tm,&now);
#else
  gmtime_r(&now,&tm);
#endif
  char today[11]{};std::strftime(today,sizeof(today),"%Y-%m-%d",&tm);return expiryDate.substr(0,10)>=today;}
};
class VisitorPermit:public Permit {public:int hours=0;};
class Violation {
 public: std::string violationId,type,date,evidencePhoto; double fineAmount=0.0; bool isPaid=false; bool paymentConfirmationRequired=false; std::shared_ptr<Vehicle> vehicle; std::string officerId;
};
class Appeal {
 public: std::string reason,status,violationId,reviewerId;
};
class Notification {
 public: std::string message,sentAt,userId; void send(){if(sentAt.empty())sentAt="queued";}
};
class Report {
 public: std::string reportType,period; bool generated=false; void generate(){generated=true;}
};
class StudentInformationSystem {public:[[nodiscard]] bool verifyEnrollment(const std::string& id)const{return !id.empty();}};
class NotificationGateway {public:[[nodiscard]] bool sendMessage(const User&,const std::string& msg)const{if(msg.empty())return false;outbox.push_back(msg);return true;}mutable std::vector<std::string> outbox;};

inline Permit Student::applyForPermit(){Permit p;p.userId=userId();return p;}
inline void Student::payFine(Violation& v){v.paymentConfirmationRequired=true;}
inline int Student::viewAvailability()const{int spaces=0;for(const auto& permit:permits)if(permit&&permit->zone)spaces+=permit->zone->getAvailableSpaces();return spaces;}
inline Appeal Student::submitAppeal(Violation& v){Appeal a;a.violationId=v.violationId;return a;}
inline Permit Faculty::applyForPermit(){Permit p;p.userId=userId();return p;}
inline void Faculty::payFine(Violation& v){v.paymentConfirmationRequired=true;}
inline int Faculty::viewAvailability()const{int spaces=0;for(const auto& permit:permits)if(permit&&permit->zone)spaces+=permit->zone->getAvailableSpaces();return spaces;}
inline Appeal Faculty::submitAppeal(Violation& v){Appeal a;a.violationId=v.violationId;return a;}
inline VisitorPermit Visitor::requestVisitorPermit(){VisitorPermit p;p.userId=userId();p.issueDate=visitDate;return p;}
inline bool EnforcementOfficer::checkPermit(const std::string& plate)const{return std::any_of(knownPermits.begin(),knownPermits.end(),[&](const auto& permit){return permit&&permit->vehicle&&permit->vehicle->active&&permit->vehicle->plateNumber==plate&&permit->isValid();});}
inline Violation EnforcementOfficer::recordViolation(Violation& v){violations.push_back(std::make_shared<Violation>(v));return v;}
inline bool GateOfficer::verifyPermit(const std::string& qr)const{return std::find(activeQrCodes.begin(),activeQrCodes.end(),qr)!=activeQrCodes.end();}
inline void GateOfficer::overrideGate(Gate& gate){gate.open();}
inline void SystemAdministrator::managePermissions(User& user){user.permissions.clear();user.permissions.push_back("role:"+user.roleName());}
inline void SystemAdministrator::configureZone(ParkingZone& zone){if(zone.capacity<zone.occupied)zone.capacity=zone.occupied;}
inline Report SystemAdministrator::generateReport(){Report r;r.generate();reports.push_back(std::make_shared<Report>(r));return r;}
inline void ParkingManager::allocateQuota(ParkingZone& zone){zone.allocatedQuota=std::max(zone.occupied,zone.capacity);}
inline Report ParkingManager::generateReport(){Report r;r.generate();reports.push_back(std::make_shared<Report>(r));return r;}
inline void AppealsReviewer::decideAppeal(Appeal& appeal,bool accepted){appeal.status=accepted?"accepted":"rejected";appeal.reviewerId=userId();}
