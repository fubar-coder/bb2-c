# cmake -P check-size.cmake FILE LIMIT - is FILE at most LIMIT bytes long?
# Runs after every link of the launcher blitz2 (programs/blitz2/CMakeLists.txt,
# which also has its test with broken input: a larger file must fail it).
cmake_minimum_required(VERSION 4.3)

if(NOT DEFINED CMAKE_ARGV4)
	message(FATAL_ERROR "usage: cmake -P check-size.cmake FILE LIMIT")
endif()
set(file "${CMAKE_ARGV3}")
set(limit "${CMAKE_ARGV4}")
if(NOT EXISTS "${file}")
	message(FATAL_ERROR "size: ${file} does not exist")
endif()
file(SIZE "${file}" size)
if(size GREATER limit)
	message(FATAL_ERROR "size: ${file} has ${size} bytes, more than ${limit}")
endif()
message(STATUS "size: ${file} has ${size} bytes, limit ${limit}")
