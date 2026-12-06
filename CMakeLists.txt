cmake_minimum_required(VERSION 3.26.0 FATAL_ERROR)
project(MarshmallowRoaster VERSION 0.1.0 LANGUAGES C CXX)

# Allows usage of configure time content
include(FetchContent)

add_subdirectory(Utils)

find_package(ixwebsocket CONFIG REQUIRED)

set(_MarshmallowRoaster_cpp_headers
	third_party/html_coder/html_coder.hpp
	Roaster.hpp
)

set(_MarshmallowRoaster_cpp_sources
	third_party/html_coder/html_coder.cpp
	Roaster.cpp
	main.cpp
)

add_executable(MarshmallowRoaster
	${_MarshmallowRoaster_cpp_headers}
	${_MarshmallowRoaster_cpp_sources}
)

# Prevent windows.h from defining min and max macros
target_compile_definitions(MarshmallowRoaster PUBLIC WIN32_LEAN_AND_MEAN NOMINMAX)

target_compile_features(MarshmallowRoaster PUBLIC cxx_std_17)

target_link_libraries(MarshmallowRoaster PRIVATE Utils bcrypt ixwebsocket::ixwebsocket)