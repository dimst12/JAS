cmake_minimum_required(VERSION 3.16)
project(JAS LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_AUTOMOC ON)

find_package(OpenCV REQUIRED)
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

file(GLOB JAS_SOURCES
        src/hashing/*.cpp
        src/funcs/*.cpp
        src/gui/*.cpp)
# main_gui.cpp is superseded by src/main.cpp
list(REMOVE_ITEM JAS_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/gui/main_gui.cpp)

add_executable(JASApp src/main.cpp ${JAS_SOURCES})

target_include_directories(JASApp PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(JASApp PRIVATE ${OpenCV_LIBS} Qt${QT_VERSION_MAJOR}::Widgets)