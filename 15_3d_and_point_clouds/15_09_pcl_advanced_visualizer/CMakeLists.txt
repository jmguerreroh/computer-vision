# CMakeLists.txt for PCL Advanced Visualizer example
# Author: José Miguel Guerrero Hernández

cmake_minimum_required(VERSION 3.16)
project(15_09_pcl_advanced_visualizer LANGUAGES C CXX)

# C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Fix for VTK 9.1 MPI issue
find_package(MPI QUIET)

# Find PCL with visualization and features
find_package(PCL 1.10 REQUIRED COMPONENTS
  common
  io
  visualization
  console
  features
)

# Executable
add_executable(15_09_pcl_advanced_visualizer main.cpp)

# Link PCL
target_include_directories(15_09_pcl_advanced_visualizer PRIVATE ${PCL_INCLUDE_DIRS})
target_link_libraries(15_09_pcl_advanced_visualizer PRIVATE ${PCL_LIBRARIES})
target_compile_definitions(15_09_pcl_advanced_visualizer PRIVATE ${PCL_DEFINITIONS})