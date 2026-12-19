#include "security/Security.hpp"
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <array>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {
constexpr int kIterations = 600000;
std::string toHex(const unsigned char* data, std::size_t size) {
  std::ostringstream out;
  out << std::hex << std::setfill('0');
  for (std::size_t i = 0; i < size; ++i) out << std::setw(2) << static_cast<unsigned int>(data[i]);
  return out.str();
}
std::vector<unsigned char> fromHex(const std::string& value) {
  if (value.size() % 2 != 0) throw std::runtime_error("Invalid encoded credential");
  std::vector<unsigned char> out;
  out.reserve(value.size() / 2);
  for (std::size_t i = 0; i < value.size(); i += 2) out.push_back(static_cast<unsigned char>(std::stoul(value.substr(i, 2), nullptr, 16)));
  return out;
}
std::vector<unsigned char> derive(const std::string& password, const std::vector<unsigned char>& salt) {
  std::vector<unsigned char> digest(32);
  if (PKCS5_PBKDF2_HMAC(password.c_str(), static_cast<int>(password.size()), salt.data(), static_cast<int>(salt.size()), kIterations, EVP_sha256(), static_cast<int>(digest.size()), digest.data()) != 1) {
    throw std::runtime_error("Password derivation failed");
  }
  return digest;
}
}

namespace Security {
std::string hashPassword(const std::string& password) {
  std::array<unsigned char, 16> salt{};
  if (RAND_bytes(salt.data(), static_cast<int>(salt.size())) != 1) throw std::runtime_error("Secure random generation failed");
  const std::vector<unsigned char> saltVector(salt.begin(), salt.end());
  const auto digest = derive(password, saltVector);
  return "pbkdf2_sha256$" + std::to_string(kIterations) + "$" + toHex(salt.data(), salt.size()) + "$" + toHex(digest.data(), digest.size());
}

bool verifyPassword(const std::string& password, const std::string& encoded) {
  try {
    const auto first = encoded.find('$');
    const auto second = encoded.find('$', first + 1);
    const auto third = encoded.find('$', second + 1);
    if (first == std::string::npos || second == std::string::npos || third == std::string::npos || encoded.substr(0, first) != "pbkdf2_sha256" || std::stoi(encoded.substr(first + 1, second - first - 1)) != kIterations) return false;
    const auto salt = fromHex(encoded.substr(second + 1, third - second - 1));
    const auto expected = fromHex(encoded.substr(third + 1));
    const auto actual = derive(password, salt);
    return expected.size() == actual.size() && CRYPTO_memcmp(expected.data(), actual.data(), actual.size()) == 0;
  } catch (...) { return false; }
}

std::string randomToken(std::size_t bytes) {
  if (bytes == 0 || bytes > 256) throw std::invalid_argument("Random token size is out of range");
  std::vector<unsigned char> data(bytes);
  if (RAND_bytes(data.data(), static_cast<int>(data.size())) != 1) throw std::runtime_error("Secure random generation failed");
  return toHex(data.data(), data.size());
}

std::string sha256Hex(const std::string& value) {
  std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
  unsigned int size = 0;
  if (EVP_Digest(value.data(), value.size(), digest.data(), &size, EVP_sha256(), nullptr) != 1) throw std::runtime_error("SHA-256 failed");
  return toHex(digest.data(), size);
}
}
