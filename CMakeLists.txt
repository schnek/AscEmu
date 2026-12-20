# Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
cmake_minimum_required(VERSION 3.25)

project(AscEmu)

enable_testing()

# cmake options
include(cmake/Options.cmake)

# perform system tasks
include(cmake/CheckSystem.cmake)

# add dependencies
add_subdirectory(dep)

# add executables
add_subdirectory(src)

# add script libraries
add_subdirectory(src/scripts)

if (BUILD_UTF8_SELFTEST)
    add_subdirectory(tests/utf8)
endif ()

# install db updates
install(DIRECTORY ${INSTALL_DB_FILES} DESTINATION sql FILES_MATCHING PATTERN "*.sql")
