cmake_minimum_required(VERSION 3.10)

project(ImageSegmentation)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

file(GLOB SOURCES "src/*.cpp")

add_executable(image_segmentation ${SOURCES})

enable_testing()

file(GLOB TEST_SOURCES "tests/*.cpp")

add_executable(image_tests ${TEST_SOURCES} src/Image.cpp src/BMPReader.cpp src/Processing.cpp)

target_include_directories(image_tests PRIVATE include)

add_test(NAME image_tests COMMAND image_tests)
