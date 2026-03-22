#pragma once
#include "MidiParser.h"
#include "Config.h"
#include "Effects.h"
#include "Oscillator.h"
#include <vector>
#include <cstdint>
#include <string>

class MidiRenderer {
public:
    MidiRenderer(uint32_t sampleRate, const SynthConfig& config);

    // Render a parsed MIDI file to a sample buffer
    std::vector<int16_t> render(const MidiFile& midi);

private:
    uint32_t    sampleRate_;
    SynthConfig config_;

    // Convert MIDI note number to frequency
    static float midiNoteToFreq(uint8_t note);

    // Mix all channel buffers together
    std::vector<int16_t> mixChannels(
        const std::vector<std::vector<int16_t>>& channels);
};