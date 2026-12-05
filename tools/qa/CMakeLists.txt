cmake_minimum_required(VERSION 3.22)
project(LAEEBQA LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
get_filename_component(ROOT "../.." ABSOLUTE)
add_executable(cpu_checks cpu_checks.cpp
  ${ROOT}/engine/simulation/ParticleSystem.cpp
  ${ROOT}/engine/simulation/PyroSolver.cpp
  ${ROOT}/engine/simulation/FluidSolver.cpp
  ${ROOT}/engine/core/Log.cpp)
target_include_directories(cpu_checks PRIVATE ${ROOT} ${ROOT}/third_party/glm)
enable_testing()
add_test(NAME cpu_checks COMMAND cpu_checks)
