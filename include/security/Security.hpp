#pragma once
#include <string>

namespace Security {
[[nodiscard]] std::string hashPassword(const std::string& password);
[[nodiscard]] bool verifyPassword(const std::string& password, const std::string& encoded);
[[nodiscard]] std::string randomToken(std::size_t bytes = 32);
[[nodiscard]] std::string sha256Hex(const std::string& value);
}
