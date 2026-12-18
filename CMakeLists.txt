cmake_minimum_required(VERSION 3.16)
project(boids LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)
find_package(SDL2_ttf REQUIRED)

add_executable(boids src/boids_standard.cpp)
target_link_libraries(boids PRIVATE SDL2::SDL2 SDL2_ttf::SDL2_ttf)



add_executable(center_gather src/center_gather.cpp)
target_link_libraries(center_gather PRIVATE SDL2::SDL2)

add_executable(leader_follow src/leader_follow.cpp)
target_link_libraries(leader_follow PRIVATE SDL2::SDL2)

add_executable(leader_follow_with_seperate src/leader_follow_with_seperate.cpp)
target_link_libraries(leader_follow_with_seperate PRIVATE SDL2::SDL2)


