cmake_minimum_required(VERSION 3.25)
project(pokerkitpp LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()

find_package(
	Python 3.12
	REQUIRED
	COMPONENTS Interpreter Development.Module
)
find_package(nanobind CONFIG REQUIRED)

file(GLOB SOURCES CONFIGURE_DEPENDS src/*.cpp)

nanobind_add_module(pokerkitpp NB_STATIC NOMINSIZE python/pokerkitpp.cpp ${SOURCES})
target_include_directories(pokerkitpp PRIVATE include)
target_compile_options(pokerkitpp PRIVATE -std=c++26 -mbmi -mbmi2 -mpopcnt)

if(CMAKE_CXX_COMPILER_ID MATCHES Clang)
	target_compile_options(pokerkitpp PRIVATE -fsized-deallocation)
endif()

nanobind_add_stub(
	pokerkitpp_stub
	MODULE pokerkitpp
	OUTPUT pokerkitpp.pyi
	PYTHON_PATH $<TARGET_FILE_DIR:pokerkitpp>
	DEPENDS pokerkitpp
)

install(TARGETS pokerkitpp LIBRARY DESTINATION .)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/pokerkitpp.pyi DESTINATION .)
