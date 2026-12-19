#pragma once
#include <sqlite3.h>
#include <mutex>
#include <stdexcept>
#include <string>

class DatabaseManager {
 public:
  explicit DatabaseManager(const std::string& path);
  ~DatabaseManager();
  DatabaseManager(const DatabaseManager&) = delete;
  DatabaseManager& operator=(const DatabaseManager&) = delete;
  void initialize();
  void execute(const std::string& sql);
  [[nodiscard]] sqlite3* handle() const noexcept { return db_; }
  [[nodiscard]] std::recursive_mutex& mutex() noexcept { return mutex_; }
  [[nodiscard]] const std::string& path() const noexcept { return path_; }
 private:
  sqlite3* db_ = nullptr;
  std::string path_;
  std::recursive_mutex mutex_;
};

class Statement {
 public:
  Statement(sqlite3* db, const char* sql);
  ~Statement();
  Statement(const Statement&) = delete;
  Statement& operator=(const Statement&) = delete;
  [[nodiscard]] sqlite3_stmt* get() const noexcept { return statement_; }
  void bind(int index, const std::string& value);
  void bind(int index, int value);
  void bind(int index, double value);
  [[nodiscard]] bool step();
 private:
  sqlite3_stmt* statement_ = nullptr;
};
