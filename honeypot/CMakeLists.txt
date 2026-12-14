cmake_minimum_required(VERSION 3.16)

project(honeypot LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Поиск библиотек
find_package(PkgConfig REQUIRED)

pkg_check_modules(LIBSSH REQUIRED IMPORTED_TARGET libssh)
pkg_check_modules(LIBPQXX REQUIRED IMPORTED_TARGET libpqxx)
pkg_check_modules(LIBPQ REQUIRED IMPORTED_TARGET libpq)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# Настройка Qt
qt_standard_project_setup()

# Серверная часть
add_executable(honeypot
    src/main.cpp
    src/SSHserver.cpp
    include/AttemptPages.h
    src/DataBase.cpp
    include/SSHserver.h
    include/DataBase.h
)

target_include_directories(honeypot PRIVATE include)

target_link_libraries(honeypot PRIVATE
    PkgConfig::LIBSSH
    PkgConfig::LIBPQXX
    PkgConfig::LIBPQ
)

# Графическая часть
qt_add_executable(honeypot_ui
    ui/main.cpp
    ui/mainwindow.cpp
    ui/mainwindow.h
    ui/mainwindow.ui
    src/DataBase.cpp
    include/DataBase.h
)

target_include_directories(honeypot_ui PRIVATE include)

target_link_libraries(honeypot_ui PRIVATE
    Qt6::Widgets
    PkgConfig::LIBPQXX
    PkgConfig::LIBPQ
)
