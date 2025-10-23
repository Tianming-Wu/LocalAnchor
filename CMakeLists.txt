cmake_minimum_required(VERSION 3.18)

project(LocalAnchor
    LANGUAGES CXX
    VERSION 1.0.0
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED on)


# include_directories("D:/Dev/Cpp/CMake/include")

find_package(SharedCppLib2 REQUIRED)

add_executable(local_anchor local_anchor.cpp la_platform.cpp)

target_link_libraries(local_anchor SharedCppLib2::basic)