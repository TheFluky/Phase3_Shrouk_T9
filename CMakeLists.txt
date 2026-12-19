cmake_minimum_required(VERSION 3.24)
project(CampusParkingManagement VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SQLite3 REQUIRED)
find_package(Crow CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(GTest CONFIG REQUIRED)

add_library(parking_core
  src/db/DatabaseManager.cpp
  src/security/Security.cpp
  src/services/ParkingService.cpp
)
target_include_directories(parking_core PUBLIC include)
target_link_libraries(parking_core PUBLIC SQLite3::SQLite3 OpenSSL::Crypto nlohmann_json::nlohmann_json)

add_executable(parking_server src/main.cpp src/controllers/ApiController.cpp)
target_link_libraries(parking_server PRIVATE parking_core Crow::Crow)
target_compile_definitions(parking_server PRIVATE
  PARKING_FRONTEND_DIR="${CMAKE_CURRENT_SOURCE_DIR}/frontend"
  _WIN32_WINNT=0x0A00
  $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>
)

if(MSVC)
  target_compile_options(parking_core PRIVATE /W4 /WX)
  target_compile_options(parking_server PRIVATE /W4 /WX)
else()
  target_compile_options(parking_core PRIVATE -Wall -Wextra -Wpedantic -Werror)
  target_compile_options(parking_server PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

include(CTest)
if(BUILD_TESTING)
  add_executable(parking_tests tests/test_acceptance.cpp)
  target_link_libraries(parking_tests PRIVATE parking_core GTest::gtest_main)
  if(MSVC)
    target_compile_options(parking_tests PRIVATE /W4 /WX)
  else()
    target_compile_options(parking_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
  include(GoogleTest)
  gtest_discover_tests(parking_tests)
endif()
