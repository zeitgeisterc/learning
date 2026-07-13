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

# OpenCV examples.
#
# Two ways to get OpenCV:
#  - BUNDLED_OPENCV=ON  : download the OpenCV source into build/_deps at
#    configure time and build it statically inside this project. No system
#    install, no environment variables; the executables are self-contained.
#    First build takes 20-60 min, afterwards it is cached.
#  - BUNDLED_OPENCV=OFF : use an installed OpenCV via find_package
#    (Ubuntu: sudo apt install libopencv-dev). Skipped if not found.
option(BUNDLED_OPENCV
    "Build OpenCV from source inside the project (no install needed)" OFF)

set(OCV_MODULES core imgproc imgcodecs videoio highgui objdetect
                features2d calib3d flann video photo)

if(BUNDLED_OPENCV)
    include(FetchContent)
    set(BUILD_SHARED_LIBS OFF)
    list(JOIN OCV_MODULES "," _ocv_build_list)
    set(BUILD_LIST ${_ocv_build_list} CACHE STRING "" FORCE)
    set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(BUILD_PERF_TESTS OFF CACHE BOOL "" FORCE)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_opencv_apps OFF CACHE BOOL "" FORCE)
    set(BUILD_JAVA OFF CACHE BOOL "" FORCE)
    set(BUILD_opencv_python3 OFF CACHE BOOL "" FORCE)
    # The IPP HAL doesn't resolve its include paths when OpenCV is built
    # as a subproject (FetchContent), so keep IPP off.
    set(WITH_IPP OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(opencv
        GIT_REPOSITORY https://github.com/opencv/opencv.git
        GIT_TAG        4.13.0
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(opencv)

    set(OpenCV_FOUND TRUE)
    set(OpenCV_VERSION "4.13.0 (bundled, static)")
    set(OpenCV_LIBS opencv_core opencv_imgproc opencv_imgcodecs opencv_videoio
                    opencv_highgui opencv_objdetect opencv_features2d opencv_video)
    # In-tree OpenCV has no aggregated include dir; collect the module ones.
    # opencv_modules.hpp / cvconfig.h are generated under the top-level build dir.
    set(OpenCV_INCLUDE_DIRS ${opencv_SOURCE_DIR}/include
                            ${opencv_BINARY_DIR} ${CMAKE_BINARY_DIR})
    foreach(m ${OCV_MODULES})
        list(APPEND OpenCV_INCLUDE_DIRS ${opencv_SOURCE_DIR}/modules/${m}/include)
    endforeach()
else()
    find_package(OpenCV QUIET)
endif()
if(OpenCV_FOUND)
    message(STATUS "OpenCV ${OpenCV_VERSION} found — building examples/opencv")
    foreach(name 01_basics 02_transform 03_edges_contours
                 04_face_detect 05_features 06_video
                 07_generalized_hough)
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
