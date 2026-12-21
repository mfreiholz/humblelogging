# Builds against an installed HumbleLogging to test its CMake package:
#   cmake --install build --prefix <prefix>
#   cmake -S tests/package -B build-package -DCMAKE_PREFIX_PATH=<prefix>
cmake_minimum_required(VERSION 3.14)
project(humblelogging_package_test CXX)

find_package(humblelogging 5 REQUIRED CONFIG)

add_executable(package_test main.cpp)
target_link_libraries(package_test PRIVATE humblelogging::humblelogging)

# The public headers must not cause warnings in other projects.
if(MSVC)
	target_compile_options(package_test PRIVATE /W3 /WX)
else()
	target_compile_options(package_test PRIVATE -Wall -Wextra -pedantic -Werror)
endif()
