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
