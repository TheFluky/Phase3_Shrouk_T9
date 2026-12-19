#pragma once
#include "db/DatabaseManager.hpp"
#include <nlohmann/json.hpp>
#include <string>

struct Principal {
  std::string userId;
  std::string name;
  std::string email;
  std::string role;
  std::string csrfToken;
};
struct LoginResult { Principal principal; std::string sessionToken; };

class ParkingService {
 public:
  explicit ParkingService(DatabaseManager& database) : database_(database) {}
  LoginResult registerUser(const nlohmann::json& request);
  LoginResult login(const std::string& email, const std::string& password);
  Principal authenticate(const std::string& token);
  void logout(const std::string& token);
  nlohmann::json listZones();
  nlohmann::json listVehicles(const std::string& userId);
  nlohmann::json addVehicle(const std::string& userId, const nlohmann::json& request);
  nlohmann::json listPermits(const std::string& userId);
  nlohmann::json applyPermit(const std::string& userId, const nlohmann::json& request);
  nlohmann::json reviewPermit(const std::string& reviewerId, const std::string& applicationId, bool approve, const std::string& reason);
  nlohmann::json confirmPermitPayment(const std::string& userId, const std::string& permitId, bool confirmed);
  nlohmann::json verifyQr(const std::string& qrCode);
  nlohmann::json recordViolation(const std::string& officerId, const nlohmann::json& request);
  nlohmann::json payFine(const std::string& userId, const std::string& violationId, bool confirmed);
  nlohmann::json submitAppeal(const std::string& userId, const std::string& violationId, const std::string& reason);
  nlohmann::json decideAppeal(const std::string& reviewerId, const std::string& appealId, bool accepted, const std::string& notes);
  nlohmann::json listNotifications(const std::string& userId);
  nlohmann::json generateReport(const std::string& type, const std::string& from, const std::string& to);
  nlohmann::json setZone(const nlohmann::json& request);
  void audit(const std::string& userId, const std::string& action, const std::string& type, const std::string& id, const std::string& details);
 private:
  DatabaseManager& database_;
};
