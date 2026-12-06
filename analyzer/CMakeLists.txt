cmake_minimum_required(VERSION 3.10)
project(interval_analysis)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(LLVM 14 REQUIRED CONFIG)
list(APPEND CMAKE_MODULE_PATH "${LLVM_CMAKE_DIR}")
include(HandleLLVMOptions)
include(AddLLVM)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")

add_definitions(${LLVM_DEFINITIONS})
include_directories(${LLVM_INCLUDE_DIRS} include)
link_directories(${LLVM_LIBRARY_DIRS} ${CMAKE_CURRENT_BINARY_DIR})

add_llvm_library(IntervalPass MODULE
  src/Interval.cpp
  src/MemoryObjects.cpp
  src/Interprocedural.cpp
  src/Transfer.cpp
  src/Pointers.cpp
  src/Refine.cpp
  src/ChaoticIteration.cpp
  src/Narrowing.cpp
  src/OverflowDetector.cpp
  src/OOBDetector.cpp
  src/IntervalAnalysis.cpp
)
