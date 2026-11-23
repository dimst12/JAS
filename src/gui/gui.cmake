# Usage: add `include(src/gui/gui.cmake)` to the main CMakeLists.txt
# (after project()). Builds a second executable, JASGui, next to JASApp.

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
find_package(OpenCV REQUIRED COMPONENTS core imgproc videoio)

get_filename_component(JAS_SRC_DIR "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
file(GLOB JAS_HASH_SOURCES
    "${JAS_SRC_DIR}/hashing/*.cpp"
    "${JAS_SRC_DIR}/funcs/*.cpp")

add_executable(JASGui
    ${CMAKE_CURRENT_LIST_DIR}/main_gui.cpp
    ${CMAKE_CURRENT_LIST_DIR}/mainwindow.cpp
    ${CMAKE_CURRENT_LIST_DIR}/mainwindow.h
    ${CMAKE_CURRENT_LIST_DIR}/change_detector.cpp
    ${JAS_HASH_SOURCES})

target_compile_features(JASGui PRIVATE cxx_std_17)
target_include_directories(JASGui PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(JASGui PRIVATE ${OpenCV_LIBS} Qt${QT_VERSION_MAJOR}::Widgets)
