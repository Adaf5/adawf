#pragma once
#include <cmath>
#include <string>
#include <stdexcept>

inline float note(const std::string& name) {
    if (name.size() < 2) throw std::invalid_argument("Invalid note: " + name);

    int semitone = 0;
    size_t i = 0;

    switch (std::toupper(name[i++])) {
        case 'C': semitone =  0; break;
        case 'D': semitone =  2; break;
        case 'E': semitone =  4; break;
        case 'F': semitone =  5; break;
        case 'G': semitone =  7; break;
        case 'A': semitone =  9; break;
        case 'B': semitone = 11; break;
        default: throw std::invalid_argument("Unknown note letter: " + name);
    }

    //account for accidentals
    if (name[i] == '#') { semitone++; i++; }
    else if (name[i] == 'b') { semitone--; i++; }

    //self explanatory, but still, add 1 since it starts at c-1
    int octave = std::stoi(name.substr(i));

    //midi parser
    int midi = (octave + 1) * 12 + semitone;
    return 440.0f * std::pow(2.0f, (midi - 69) / 12.0f);
}

//rest timer
constexpr float REST = 0.0f;