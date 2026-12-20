# utf8proc 2.12.0 (MIT license; Unicode data license in LICENSE.md)
add_library(utf8proc STATIC
    utf8proc.c
    utf8proc.h
)

target_include_directories(utf8proc
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(utf8proc
    PUBLIC UTF8PROC_STATIC
    PRIVATE UTF8PROC_EXPORTS
)
