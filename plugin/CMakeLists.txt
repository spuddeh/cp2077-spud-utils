cmake_minimum_required(VERSION 3.21)
project(SpudUtils LANGUAGES CXX)

include(red4ext-plugin.cmake)

add_library(SpudUtils SHARED src/Main.cpp src/WorldSpeed.cpp src/Waypoint.cpp)
red4ext_plugin(SpudUtils)
