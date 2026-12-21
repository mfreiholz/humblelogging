include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(library_name humblelogging)
set(library_include_dir ${CMAKE_CURRENT_SOURCE_DIR}/include)
set(library_src_dir ${CMAKE_CURRENT_SOURCE_DIR}/src)

set(headers
	${library_include_dir}/${library_name}/appender/asyncappender.h
	${library_include_dir}/${library_name}/appender/consoleappender.h
	${library_include_dir}/${library_name}/appender/dailyfileappender.h
	${library_include_dir}/${library_name}/appender/fileappender.h
	${library_include_dir}/${library_name}/appender/nullappender.h
	${library_include_dir}/${library_name}/appender/rollingfileappender.h
	${library_include_dir}/${library_name}/formatter/simpleformatter.h
	${library_include_dir}/${library_name}/formatter/patternformatter.h
	${library_include_dir}/${library_name}/util/patternconfigregistry.h
	${library_include_dir}/${library_name}/util/processinfo.h
	${library_include_dir}/${library_name}/util/fmt.h
	${library_include_dir}/${library_name}/appender.h
	${library_include_dir}/${library_name}/configuration.h
	${library_include_dir}/${library_name}/defines.h
	${library_include_dir}/${library_name}/factory.h
	${library_include_dir}/${library_name}/formatter.h
	${library_include_dir}/${library_name}/humblelogging.h
	${library_include_dir}/${library_name}/logevent.h
	${library_include_dir}/${library_name}/logger.h
	${library_include_dir}/${library_name}/loglevel.h
	${library_include_dir}/${library_name}/version.h
)

set(sources
	${library_src_dir}/appender/asyncappender.cpp
	${library_src_dir}/appender/consoleappender.cpp
	${library_src_dir}/appender/dailyfileappender.cpp
	${library_src_dir}/appender/fileappender.cpp
	${library_src_dir}/appender/nullappender.cpp
	${library_src_dir}/appender/rollingfileappender.cpp
	${library_src_dir}/formatter/simpleformatter.cpp
	${library_src_dir}/formatter/patternformatter.cpp
	${library_src_dir}/util/patternconfigregistry.cpp
	${library_src_dir}/util/processinfo.cpp
	${library_src_dir}/util/filepath.h
	${library_src_dir}/util/timeformat.h
	${library_src_dir}/appender.cpp
	${library_src_dir}/configuration.cpp
	${library_src_dir}/factory.cpp
	${library_src_dir}/formatter.cpp
	${library_src_dir}/logevent.cpp
	${library_src_dir}/logger.cpp
	${library_src_dir}/loglevel.cpp
)

if(BuildShared)
	set(StaticOrShared "SHARED")
else(BuildShared)
	set(StaticOrShared "STATIC")
endif(BuildShared)

add_library(
	${library_name}
	${StaticOrShared}
	${sources}
	${headers}
)

add_library(${library_name}::${library_name} ALIAS ${library_name})

target_include_directories(
	${library_name}
	PUBLIC
		$<BUILD_INTERFACE:${library_include_dir}>
		$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_features(${library_name} PUBLIC cxx_std_17)

# Minor versions may change the size of classes, so programs must not load a
# shared library of another minor version.
set_target_properties(
	${library_name}
	PROPERTIES
		VERSION ${humblelogging_VERSION}
		SOVERSION ${humblelogging_VERSION_MAJOR}.${humblelogging_VERSION_MINOR}
)

find_package(Threads REQUIRED)
target_link_libraries(${library_name} PUBLIC Threads::Threads)

if(BuildShared)
	target_compile_definitions(
		${library_name}
		PRIVATE HUMBLELOGGING_EXPORT
		PUBLIC HUMBLELOGGING_SHARED
	)
endif(BuildShared)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${headers} ${sources})

#
# Install, with a CMake package for find_package(humblelogging)
#

set(config_install_dir ${CMAKE_INSTALL_LIBDIR}/cmake/${library_name})

install(
	TARGETS ${library_name}
	EXPORT ${library_name}Targets
	RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
	LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
	ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(
	DIRECTORY ${library_include_dir}/${library_name}
	DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(
	EXPORT ${library_name}Targets
	NAMESPACE ${library_name}::
	DESTINATION ${config_install_dir}
)

configure_package_config_file(
	${CMAKE_CURRENT_SOURCE_DIR}/${library_name}Config.cmake.in
	${CMAKE_CURRENT_BINARY_DIR}/${library_name}Config.cmake
	INSTALL_DESTINATION ${config_install_dir}
)

write_basic_package_version_file(
	${CMAKE_CURRENT_BINARY_DIR}/${library_name}ConfigVersion.cmake
	VERSION ${humblelogging_VERSION}
	COMPATIBILITY SameMajorVersion
)

install(
	FILES
		${CMAKE_CURRENT_BINARY_DIR}/${library_name}Config.cmake
		${CMAKE_CURRENT_BINARY_DIR}/${library_name}ConfigVersion.cmake
	DESTINATION ${config_install_dir}
)
