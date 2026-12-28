cmake_minimum_required(VERSION 3.16)

project(glacier-transferengine
    VERSION 0.1.0
    DESCRIPTION "Glacier share/transfer plugins and UI")

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(GNUInstallDirs)
include(FeatureSummary)

find_package(Qt6 COMPONENTS Core DBus Qml Quick REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(NEMO_TRANSFERENGINE nemotransferengine-qt6 REQUIRED IMPORTED_TARGET)

add_subdirectory(plugins/bluetooth)
add_subdirectory(common)

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
