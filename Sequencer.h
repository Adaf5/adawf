#pragma once
#include "Oscillator.h"
#include <vector>
#include <string>

struct Note {
    float frequency;   // Hz — use note("A4") or REST
    float duration;    // seconds
};

class Sequencer {
public:
    Sequencer& setSampleRate(uint32_t sr);
    Sequencer& setOscillator(Oscillator osc);  // template oscillator for all notes
    Sequencer& addNote(float frequency, float duration);
    Sequencer& addNote(const std::string& name, float duration);  // e.g. "C#4"
    Sequencer& addRest(float duration);
    Sequencer& clear();

    std::vector<int16_t> render();

    // Mix two buffers, normalising to prevent clipping
    static std::vector<int16_t> mix(const std::vector<int16_t>& a,
                                     const std::vector<int16_t>& b);

private:
    uint32_t            sampleRate_ = 44100;
    Oscillator          osc_;
    std::vector<Note>   notes_;
};