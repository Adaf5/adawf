#pragma once
#include "Envelope.h"
#include <cstdint>
#include <vector>

class NoiseGenerator {
public:
    enum class Type { White, Pink, Brown };

    NoiseGenerator& setType(Type t);
    NoiseGenerator& setDuration(float seconds);
    NoiseGenerator& setSampleRate(uint32_t sr);
    NoiseGenerator& setAmplitude(float amp);
    NoiseGenerator& setEnvelope(ADSR adsr);
    NoiseGenerator& setSeed(uint32_t seed);

    std::vector<int16_t> render() const;

private:
    Type     type_       = Type::White;
    float    duration_   = 1.0f;
    uint32_t sampleRate_ = 44100;
    float    amplitude_  = 0.3f;
    uint32_t seed_       = 42;
    ADSR     adsr_       = ADSRPresets::organ();
};