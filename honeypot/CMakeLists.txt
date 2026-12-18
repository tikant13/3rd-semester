cmake_minimum_required(VERSION 3.16)

project(honeypot LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Поиск библиотек
find_package(PkgConfig REQUIRED)

pkg_check_modules(LIBSSH REQUIRED IMPORTED_TARGET libssh)
pkg_check_modules(LIBPQXX REQUIRED IMPORTED_TARGET libpqxx)
pkg_check_modules(LIBPQ REQUIRED IMPORTED_TARGET libpq)
pkg_check_modules(LIBSODIUM REQUIRED IMPORTED_TARGET libsodium)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Concurrent)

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
    ui/registerwindow.h
    ui/registerwindow.cpp
    ui/registerwindow.ui
    ui/LoginWindow.cpp
    ui/LoginWindow.h
    ui/LoginWindow.ui
    ui/connectionwindow.h
    ui/connectionwindow.cpp
    ui/connectionwindow.ui
)

target_include_directories(honeypot_ui PRIVATE include)

target_link_libraries(honeypot_ui PRIVATE
    Qt6::Widgets
    Qt6::Network
    Qt6::Concurrent
    PkgConfig::LIBPQXX
    PkgConfig::LIBPQ
    PkgConfig::LIBSODIUM
)

# Модуль проверки авторизации
add_executable(panel_check
    src/panel_check.cpp
)

target_link_libraries(panel_check PRIVATE
    PkgConfig::LIBPQXX
    PkgConfig::LIBPQ
    PkgConfig::LIBSODIUM
)

# Исправление проблемы double free в libpqxx 7.10.0
if(CMAKE_SYSTEM_NAME STREQUAL "Linux"
   AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
   AND LIBPQXX_VERSION VERSION_EQUAL "7.10.0")

    set(PQXX_MAP "${CMAKE_CURRENT_SOURCE_DIR}/pqxx-local.map")

    foreach(target IN ITEMS honeypot honeypot_ui panel_check)

        target_link_options(${target} PRIVATE
            "LINKER:--version-script=${PQXX_MAP}"
        )

        set_property(TARGET ${target}
            APPEND PROPERTY LINK_DEPENDS "${PQXX_MAP}"
        )

    endforeach()

endif()
