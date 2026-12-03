cmake_minimum_required(VERSION 3.21)
project(OOP_C_plus_plus LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Лабораторні на Qt. Lab_1 і Lab_2 — WinAPI, їх цей CMake не збирає.
add_subdirectory(Lab_3)
add_subdirectory(Lab_4)
add_subdirectory(Lab_5)
add_subdirectory(Lab_6)
