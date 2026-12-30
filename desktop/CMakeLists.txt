cmake_minimum_required(VERSION 3.16)
project(grant_desktop LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Widgets Bluetooth)
find_package(Qt6Keychain REQUIRED)
find_package(OpenSSL REQUIRED COMPONENTS Crypto)

qt_add_executable(grant_desktop
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.ui
    src/BleConnection.cpp
    src/BleAuthentication.cpp
    include/MainWindow.h
    include/BleConnection.h
    include/BleAuthentication.h
)

set_target_properties(grant_desktop PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
)

target_compile_features(grant_desktop PRIVATE cxx_std_20)
target_include_directories(grant_desktop PRIVATE include ../common)
target_link_libraries(grant_desktop PRIVATE Qt6::Widgets Qt6::Bluetooth qt6keychain OpenSSL::Crypto)
