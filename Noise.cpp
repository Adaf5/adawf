#include "Noise.h"
#include <random>
#include <cmath>
#include <algorithm>

NoiseGenerator& NoiseGenerator::setType(Type t)        { type_       = t;  return *this; }
NoiseGenerator& NoiseGenerator::setDuration(float d)   { duration_   = d;  return *this; }
NoiseGenerator& NoiseGenerator::setSampleRate(uint32_t s){sampleRate_= s;  return *this; }
NoiseGenerator& NoiseGenerator::setAmplitude(float a)  { amplitude_  = a;  return *this; }
NoiseGenerator& NoiseGenerator::setEnvelope(ADSR a)    { adsr_       = a;  return *this; }
NoiseGenerator& NoiseGenerator::setSeed(uint32_t s)    { seed_       = s;  return *this; }

std::vector<int16_t> NoiseGenerator::render() const {
    uint32_t n = static_cast<uint32_t>(sampleRate_ * duration_);
    std::vector<int16_t> samples(n);

    std::mt19937 rng(seed_);
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);

    float accumulated = 0.0f;                    // brown
    const int PINK_ROWS = 16;
    std::vector<float> rows(PINK_ROWS, 0.0f);    // pink
    float runningSum = 0.0f;

    for (uint32_t i = 0; i < n; ++i) {
        float value = 0.0f;

        switch (type_) {
            case Type::White:
                value = dist(rng);
                break;

            case Type::Pink: {
                int bit = __builtin_ctz(i == 0 ? 1 : i);
                if (bit < PINK_ROWS) {
                    runningSum -= rows[bit];
                    rows[bit]   = dist(rng);
                    runningSum += rows[bit];
                }
                value = std::clamp((runningSum + dist(rng)) / (PINK_ROWS + 1), -1.0f, 1.0f);
                break;
            }

            case Type::Brown:
                accumulated = std::clamp(0.998f * accumulated + 0.02f * dist(rng), -1.0f, 1.0f);
                value = accumulated;
                break;
        }

        float t    = static_cast<float>(i) / sampleRate_;
        float env  = adsr_.evaluate(t, duration_);
        samples[i] = static_cast<int16_t>(amplitude_ * env * 32767.0f * value);
    }
    return samples;
}