cmake_minimum_required(VERSION 3.16)
project(dogleg CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_library(dogleg_core STATIC
  src/parser.cpp
  src/analyze.cpp
  src/report_text.cpp
  src/report_html.cpp
)
target_include_directories(dogleg_core PUBLIC src)
target_compile_options(dogleg_core PRIVATE -Wall -Wextra)

add_executable(dogleg src/main.cpp)
target_link_libraries(dogleg PRIVATE dogleg_core)
target_compile_options(dogleg PRIVATE -Wall -Wextra)

enable_testing()
add_executable(dogleg_tests
  tests/test_main.cpp
  tests/test_parser.cpp
  tests/test_geometry.cpp
  tests/test_analyze.cpp
  tests/test_spacing.cpp
  tests/test_turns.cpp
  tests/test_crossings.cpp
  tests/test_near.cpp
  tests/test_html.cpp
)
target_link_libraries(dogleg_tests PRIVATE dogleg_core)
add_test(NAME dogleg_tests COMMAND dogleg_tests)
add_test(NAME cli_example COMMAND dogleg ${CMAKE_SOURCE_DIR}/examples/hallbacken.course)
add_test(NAME cli_one_course
  COMMAND dogleg --course "Yellow Short" ${CMAKE_SOURCE_DIR}/examples/hallbacken.course)
set_tests_properties(cli_one_course PROPERTIES
  PASS_REGULAR_EXPRESSION "Yellow Short"
  FAIL_REGULAR_EXPRESSION "== Blue Long;control 3[3-9] is not used")
add_test(NAME cli_html
  COMMAND dogleg --format html ${CMAKE_SOURCE_DIR}/examples/hallbacken.course)
set_tests_properties(cli_html PROPERTIES PASS_REGULAR_EXPRESSION "<svg viewBox")
add_test(NAME cli_strict_clean
  COMMAND dogleg --strict ${CMAKE_SOURCE_DIR}/examples/clean.course)
add_test(NAME cli_strict_findings
  COMMAND dogleg --strict ${CMAKE_SOURCE_DIR}/examples/hallbacken.course)
set_tests_properties(cli_strict_findings PROPERTIES WILL_FAIL TRUE)
add_test(NAME cli_unknown_course
  COMMAND dogleg --course Nope ${CMAKE_SOURCE_DIR}/examples/hallbacken.course)
set_tests_properties(cli_unknown_course PROPERTIES WILL_FAIL TRUE)
