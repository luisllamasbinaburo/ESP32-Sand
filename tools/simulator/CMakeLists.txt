cmake_minimum_required(VERSION 3.10)
project(sand_sim CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The real sketch logic, with the ESP-NOW link replaced by a stub
set(SKETCH_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../Sand)

add_executable(sand_sim main.cpp ${SKETCH_DIR}/SandGrid.cpp fake/SandLinkSim.cpp)
target_include_directories(sand_sim PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/fake ${SKETCH_DIR})

if(MSVC)
  target_compile_options(sand_sim PRIVATE /W3 /wd4244 /wd4305 /D_CRT_SECURE_NO_WARNINGS)
else()
  target_compile_options(sand_sim PRIVATE -Wall -Wextra)
endif()
