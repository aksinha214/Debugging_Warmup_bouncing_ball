cmake_minimum_required(VERSION 3.21)
project(Debugging_WarmUp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# IMPORTANT: Multimedia is required in BOTH desktop and WebAssembly builds.
# The previous Tone Matrix Studio project used QAudioSink for its working sound.
find_package(Qt6 6.12 REQUIRED COMPONENTS Widgets Multimedia)

qt_add_executable(BouncingBalls
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/Ball.h
    src/Ball.cpp
    src/StringInstrument.h
    src/StringInstrument.cpp
    src/AudioOutput.h
    src/AudioOutput.cpp
    src/BouncingBallsWidget.h
    src/BouncingBallsWidget.cpp
    src/DebugTests.h
    src/DebugTests.cpp
)

target_link_libraries(BouncingBalls PRIVATE Qt6::Widgets Qt6::Multimedia)
target_compile_definitions(BouncingBalls PRIVATE QT_DEPRECATED_WARNINGS)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(BouncingBalls PRIVATE
        $<$<CONFIG:Debug>:-O0>
        $<$<CONFIG:Debug>:-g>
        -Wall -Wextra -Wpedantic
    )
endif()

# Deliberately unsafe memory examples are isolated from the GUI application.
# They are native-only and are never launched by the Run Tests button.
if(NOT EMSCRIPTEN)
    add_executable(MemoryErrorProbe src/MemoryErrorProbe.cpp)
    target_compile_features(MemoryErrorProbe PRIVATE cxx_std_17)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(MemoryErrorProbe PRIVATE -O0 -g -Wall -Wextra)
    endif()
endif()

message(STATUS "BouncingBalls: Qt Widgets + Qt Multimedia QAudioSink")
if(EMSCRIPTEN)
    message(STATUS "WebAssembly audio: same QAudioSink + Karplus-Strong sample path as Tone Matrix Studio")
endif()
