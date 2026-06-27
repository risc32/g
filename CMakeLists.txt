cmake_minimum_required(VERSION 4.1)
project(g)

# Включаем FetchContent
include(FetchContent)

# Объявляем termcolor
FetchContent_Declare(
        termcolor
        GIT_REPOSITORY https://github.com/ikalnytskyi/termcolor.git
        GIT_TAG master  # или можно указать конкретный тег/коммит
)

# Делаем доступным (для header-only библиотек не нужно собирать)
FetchContent_MakeAvailable(termcolor)

# Если библиотека не имеет CMake-конфигурации (многие старые версии), используйте:
# FetchContent_GetProperties(termcolor)
# if(NOT termcolor_POPULATED)
#     FetchContent_Populate(termcolor)
# endif()

set(ASMJIT_BUILD_OBJECTS ON CACHE BOOL "Build asmjit objects")

set(CMAKE_CXX_STANDARD 26)

set(BISON_EXECUTABLE "C:/msys64/usr/bin/bison.exe")
set(FLEX_EXECUTABLE "C:/msys64/usr/bin/flex.exe")
#
#find_package(FLEX REQUIRED)
#find_package(BISON REQUIRED)

set(LEXER_FILE ${CMAKE_CURRENT_SOURCE_DIR}/src/front/lexer.ll)
set(PARSER_FILE ${CMAKE_CURRENT_SOURCE_DIR}/src/front/bison.yy)

#BISON_TARGET(Parser
#        ${PARSER_FILE}
#        ${CMAKE_CURRENT_SOURCE_DIR}/src/front/parser.cpp COMPILE_FLAGS "-d -v"
#)
#
#FLEX_TARGET(Lexer
#        ${LEXER_FILE}
#        ${CMAKE_CURRENT_SOURCE_DIR}/src/front/lexer.cpp COMPILE_FLAGS "-d"
#)

#ADD_FLEX_BISON_DEPENDENCY(Lexer Parser)

add_executable(g
        main.cpp
        src/back/gvm/expr/variable.cpp
        src/back/gvm/types.cpp
        #        ${BISON_Parser_OUTPUTS}
        #        ${FLEX_Lexer_OUTPUTS}
)

target_include_directories(g PRIVATE
        ${CMAKE_CURRENT_BINARY_DIR}
        include
)

# Если используете старую версию termcolor (без CMake), то:
# target_include_directories(g PRIVATE ${termcolor_SOURCE_DIR})