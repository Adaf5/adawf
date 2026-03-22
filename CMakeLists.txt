cmake_minimum_required(VERSION 3.10)
project(adawf)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

add_executable(adawf
    main.cpp
    WavWriter.cpp
    Envelope.cpp
    Oscillator.cpp
    Noise.cpp
    Sequencer.cpp
    Effects.cpp
    MidiParser.cpp
    MidiRenderer.cpp
    Config.cpp
)

target_compile_options(adawf PRIVATE -Wall -O2)