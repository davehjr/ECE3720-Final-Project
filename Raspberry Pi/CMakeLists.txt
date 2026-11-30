cmake_minimum_required(VERSION 3.13)
project(trafficdet)

find_package(OpenCV REQUIRED)

add_executable(app
    trafficdet.cpp
)

target_include_directories(app PRIVATE
    ${OpenCV_INCLUDE_DIRS}
)

add_subdirectory(/home/davehjr/source edge_impulse_build)

target_link_libraries(app PRIVATE
    ${OpenCV_LIBS}
)
