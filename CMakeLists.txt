cmake_minimum_required(VERSION 3.16)
project(rs3pro_gps_pointing CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(rs3
    src/crc.cpp
    src/protocol.cpp
    src/geo.cpp
    src/gimbal_controller.cpp
)
target_include_directories(rs3 PUBLIC include)

# SocketCAN transport is Linux-only.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_sources(rs3 PRIVATE src/socketcan_link.cpp)

    add_executable(point_to_gps examples/point_to_gps.cpp)
    target_link_libraries(point_to_gps PRIVATE rs3)
endif()

# OpenCV examples — built only when OpenCV is installed
# (Ubuntu: sudo apt install libopencv-dev)
find_package(OpenCV QUIET)
if(OpenCV_FOUND)
    message(STATUS "OpenCV ${OpenCV_VERSION} found — building examples/opencv")
    foreach(name 01_basics 02_transform 03_edges_contours
                 04_face_detect 05_features 06_video)
        add_executable(ocv_${name} examples/opencv/${name}.cpp)
        target_link_libraries(ocv_${name} PRIVATE ${OpenCV_LIBS})
        target_include_directories(ocv_${name} PRIVATE ${OpenCV_INCLUDE_DIRS})
    endforeach()
else()
    message(STATUS "OpenCV not found — skipping examples/opencv")
endif()

enable_testing()
add_executable(selftest tests/selftest.cpp)
target_link_libraries(selftest PRIVATE rs3)
add_test(NAME selftest COMMAND selftest)
