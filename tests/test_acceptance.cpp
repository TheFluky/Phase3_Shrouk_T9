#include "db/DatabaseManager.hpp"
#include "security/Security.hpp"
#include "services/ParkingService.hpp"
#include "models/Domain.hpp"
#include <gtest/gtest.h>

namespace {
void addRoleUser(DatabaseManager& db,const std::string& id,const std::string& role){
  Statement user(db.handle(),"INSERT INTO users(user_id,name,email,password_hash,role) VALUES(?,?,?,?,?)");
  user.bind(1,id);user.bind(2,role);user.bind(3,id+"@test.invalid");user.bind(4,Security::hashPassword("Temporary-Test-Password-42!"));user.bind(5,role);static_cast<void>(user.step());
}

TEST(DomainModel, AbstractRoleInheritanceAndCompositionAreAvailable){
  Student student("user-1","Student Example","student@campus.test","pbkdf2_sha256$hash");
  User* polymorphic=&student;
  EXPECT_EQ(polymorphic->roleName(),"Student");
  ParkingZone zone;zone.capacity=4;zone.occupied=1;
  EXPECT_EQ(zone.getAvailableSpaces(),3);
  zone.spaces.push_back(std::make_unique<ParkingSpace>());
  EXPECT_EQ(zone.spaces.size(),1U);
}
}

TEST(AuthenticationAcceptance, PasswordsAreHashedAndVehicleCountIsLimited){
  DatabaseManager db(":memory:");db.initialize();ParkingService service(db);
  const auto registered=service.registerUser({{"name","Student One"},{"email","student@example.test"},{"password","Campus-Password-2026!"},{"role","Student"},{"universityId","S-100"}});
  EXPECT_NE(registered.sessionToken,"Campus-Password-2026!");
  EXPECT_TRUE(Security::verifyPassword("Campus-Password-2026!",Security::hashPassword("Campus-Password-2026!")));
  EXPECT_FALSE(Security::verifyPassword("wrong-password",Security::hashPassword("Campus-Password-2026!")));
  service.addVehicle(registered.principal.userId,{{"plate","abc 100"}});
  service.addVehicle(registered.principal.userId,{{"plate","ABC 101"}});
  EXPECT_THROW(service.addVehicle(registered.principal.userId,{{"plate","ABC 102"}}),std::invalid_argument);
  EXPECT_EQ(service.listVehicles(registered.principal.userId).size(),2U);
}

TEST(AuthenticationAcceptance, StudentIdsCannotBeUsedByTwoAccounts){
  DatabaseManager db(":memory:");db.initialize();ParkingService service(db);
  service.registerUser({{"name","First Student"},{"email","first-id@example.test"},{"password","Campus-Password-2026!"},{"role","Student"},{"universityId","STU-77"}});
  EXPECT_THROW(service.registerUser({{"name","Second Student"},{"email","second-id@example.test"},{"password","Campus-Password-2026!"},{"role","Student"},{"universityId","stu-77"}}),std::invalid_argument);
}

TEST(PermitAcceptance, PaymentConfirmationIssuesOnlyOneActiveQrPermit){
  DatabaseManager db(":memory:");db.initialize();ParkingService service(db);addRoleUser(db,"manager-1","ParkingManager");
  const auto user=service.registerUser({{"name","Permit Holder"},{"email","permit@example.test"},{"password","Campus-Password-2026!"},{"role","Faculty"}});
  const auto vehicle=service.addVehicle(user.principal.userId,{{"plate","FAC 200"}});
  const auto app=service.applyPermit(user.principal.userId,{{"vehicleId",vehicle.at("vehicleId")},{"zoneId","north"}});
  const auto review=service.reviewPermit("manager-1",app.at("applicationId"),true,"Eligibility confirmed");
  const auto canceled=service.confirmPermitPayment(user.principal.userId,review.at("permitId"),false);
  EXPECT_EQ(canceled.at("status"),"cancelled");
  EXPECT_FALSE(service.verifyQr("").at("valid").get<bool>());
  const auto paid=service.confirmPermitPayment(user.principal.userId,review.at("permitId"),true);
  EXPECT_EQ(paid.at("status"),"active");
  EXPECT_TRUE(service.verifyQr(paid.at("qrCode")).at("valid").get<bool>());
  EXPECT_THROW(service.confirmPermitPayment(user.principal.userId,review.at("permitId"),true),std::invalid_argument);
}

TEST(VisitorAcceptance, ApprovedGuestPassGetsQrImmediatelyAlongsidePersonalPermit){
  DatabaseManager db(":memory:");db.initialize();ParkingService service(db);
  const auto host=service.registerUser({{"name","Guest Host"},{"email","guest-host@example.test"},{"password","Campus-Password-2026!"},{"role","Student"},{"universityId","G-101"}});
  const auto personal=service.addVehicle(host.principal.userId,{{"plate","HOST 100"}});
  const auto guest=Security::randomToken(16);
  Statement guestVehicle(db.handle(),"INSERT INTO vehicles(vehicle_id,user_id,plate,make,active) VALUES(?,?,?,?,0)");guestVehicle.bind(1,guest);guestVehicle.bind(2,host.principal.userId);guestVehicle.bind(3,"FRIEND 200");guestVehicle.bind(4,"Guest: Friend");static_cast<void>(guestVehicle.step());
  Statement personalPermit(db.handle(),"INSERT INTO permits(permit_id,qr_code,user_id,vehicle_id,zone_id,issue_date,expiry_date,status,is_paid,visitor) VALUES('personal-permit','personal-qr',?,?, 'north',date('now'),date('now','+365 day'),'active',1,0)");personalPermit.bind(1,host.principal.userId);personalPermit.bind(2,personal.at("vehicleId").get<std::string>());static_cast<void>(personalPermit.step());
  Statement guestPermit(db.handle(),"INSERT INTO permits(permit_id,qr_code,user_id,vehicle_id,zone_id,issue_date,expiry_date,status,is_paid,visitor,chargeable_visitor) VALUES('guest-permit','guest-qr',?,?, 'north',date('now'),date('now','+1 day'),'active',1,1,0)");guestPermit.bind(1,host.principal.userId);guestPermit.bind(2,guest);static_cast<void>(guestPermit.step());
  EXPECT_TRUE(service.verifyQr("guest-qr").at("valid").get<bool>());EXPECT_EQ(service.listPermits(host.principal.userId).size(),2U);
}

TEST(ZoneAcceptance, HourlyVisitorRateCanBeSetAndReadBack){
  DatabaseManager db(":memory:");db.initialize();ParkingService service(db);
  service.setZone({{"zoneId","north"},{"name","North Campus"},{"capacity",80},{"fee",25.0},{"hourlyRate",7.5}});
  const auto zones=service.listZones();bool found=false;for(const auto& zone:zones)if(zone.at("zoneId")=="north"){found=true;EXPECT_DOUBLE_EQ(zone.at("hourlyRate").get<double>(),7.5);}
  EXPECT_TRUE(found);
}

TEST(FineAcceptance, FineRequiresExplicitPaymentAndAppealHasReviewerHistory){
  DatabaseManager db(":memory:");db.initialize();ParkingService service(db);addRoleUser(db,"officer-1","EnforcementOfficer");addRoleUser(db,"reviewer-1","AppealsReviewer");
  const auto user=service.registerUser({{"name","Vehicle Owner"},{"email","owner@example.test"},{"password","Campus-Password-2026!"},{"role","Student"},{"universityId","S-200"}});
  service.addVehicle(user.principal.userId,{{"plate","STU 200"}});
  const auto violation=service.recordViolation("officer-1",{{"plate","STU 200"},{"type","Restricted zone"},{"fineAmount",50.0}});
  EXPECT_EQ(service.payFine(user.principal.userId,violation.at("violationId"),false).at("status"),"cancelled");
  EXPECT_EQ(service.payFine(user.principal.userId,violation.at("violationId"),true).at("status"),"paid");
  const auto appeal=service.submitAppeal(user.principal.userId,violation.at("violationId"),"The temporary sign was not visible.");
  EXPECT_EQ(service.decideAppeal("reviewer-1",appeal.at("appealId"),true,"Evidence reviewed").at("status"),"accepted");
  Statement audit(db.handle(),"SELECT count(*) FROM audit_logs WHERE action='appeal.decide'");static_cast<void>(audit.step());EXPECT_EQ(sqlite3_column_int(audit.get(),0),1);
}
