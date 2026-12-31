cmake_minimum_required(VERSION 3.25)
cmake_policy(SET CMP0091 NEW)
cmake_policy(SET CMP0141 NEW)
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "Embedded")
project(PracticeHard C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_definitions(-DWINVER=0x0501 -D_WIN32_WINNT=0x0501)
add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/Zc:threadSafeInit->)

set(SOKUMODS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../SokuMods")

add_subdirectory("${SOKUMODS_DIR}/SokuLib" "${CMAKE_CURRENT_BINARY_DIR}/SokuLib" EXCLUDE_FROM_ALL)

add_library(PracticeHard MODULE main.cpp)
target_compile_definitions(PracticeHard PRIVATE
    DIRECTINPUT_VERSION=0x0800
    _CRT_SECURE_NO_WARNINGS
    $<$<CONFIG:Debug>:_DEBUG>
)
target_link_libraries(PracticeHard PRIVATE
    SokuLib
    gdi32
    shlwapi
    user32
    advapi32
    ws2_32
    "${SOKUMODS_DIR}/lib/d3d9.lib"
    "${SOKUMODS_DIR}/lib/d3dx9.lib"
)
