cmake_minimum_required(VERSION 3.10)
project(ISA)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED True)

add_executable(disassembler main.cpp ElfFile.cpp InstructionParsing.cpp)
