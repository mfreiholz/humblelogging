add_executable(
	tests
	tests.cpp
)
target_link_libraries(
	tests
	PRIVATE humblelogging
	PRIVATE gtest
)
humblelogging_POSTBUILD_COPY(tests)

include(GoogleTest)
gtest_discover_tests(tests)

# The HL_*_FMT macros need C++20.
if("cxx_std_20" IN_LIST CMAKE_CXX_COMPILE_FEATURES)
	add_executable(
		tests_cpp20
		stdformat.cpp
	)
	set_target_properties(tests_cpp20 PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
	target_link_libraries(
		tests_cpp20
		PRIVATE humblelogging
		PRIVATE gtest_main
	)
	humblelogging_POSTBUILD_COPY(tests_cpp20)
	gtest_discover_tests(tests_cpp20)
endif()
