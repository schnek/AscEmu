# Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>

add_executable(utf8_selftest
    utf8SelfTest.cpp
    ${CMAKE_SOURCE_DIR}/src/shared/Utilities/utf8.cpp
)

target_include_directories(utf8_selftest PRIVATE
    ${CMAKE_SOURCE_DIR}/src/shared/Utilities
    ${CMAKE_SOURCE_DIR}/dep/utf8cpp
)

target_link_libraries(utf8_selftest PRIVATE utf8proc)
target_compile_features(utf8_selftest PRIVATE cxx_std_23)

add_test(NAME utf8_selftest COMMAND utf8_selftest)
