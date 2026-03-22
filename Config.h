#pragma once
#include "Oscillator.h"
#include "Envelope.h"
#include <string>
#include <vector>
#include <map>

struct ChannelConfig {
    Oscillator::Shape shape   = Oscillator::Shape::Sine;
    ADSR              adsr    = ADSRPresets::piano();
    std::vector<std::string> effects;   // "reverb", "delay", "distortion", "volume"
};

struct SynthConfig {
    std::map<int, ChannelConfig> channels;
    float       bpm           = 120.0f;
    std::string outputFolder  = "output";

    static SynthConfig load(const std::string& path);
};