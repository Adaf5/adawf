#include "Oscillator.h"
#include <cmath>
#include <iostream>
#include <algorithm>



Oscillator& Oscillator::setShape(Shape s)          { shape_      = s;    return *this; }
Oscillator& Oscillator::setFrequency(float hz)     { frequency_  = hz;   return *this; }
Oscillator& Oscillator::setDuration(float s)       { duration_   = s;    return *this; }
Oscillator& Oscillator::setSampleRate(uint32_t sr) { sampleRate_ = sr;   return *this; }
Oscillator& Oscillator::setAmplitude(float a)      { amplitude_  = a;    return *this; }
Oscillator& Oscillator::setEnvelope(ADSR a)        { adsr_       = a;    return *this; }
Oscillator& Oscillator::setDutyCycle(float d)      { dutyCycle_  = d;    return *this; }

float Oscillator::shapeFunction(float phase) const {
    constexpr float PI     = 3.1415926535f;
    constexpr float TWO_PI = 2.0f * PI;
    switch (shape_) {
        case Shape::Sine:
            return std::sin(TWO_PI * phase);
        case Shape::Square:
            return phase < 0.5f ? 1.0f : -1.0f;
        case Shape::Sawtooth:
            return 2.0f * phase - 1.0f;
        case Shape::Triangle:
            return phase < 0.5f ? 4.0f * phase - 1.0f : 3.0f - 4.0f * phase;
        case Shape::PWM:
            return phase < dutyCycle_ ? 1.0f : -1.0f;
    }
    return 0.0f;
}

std::vector<int16_t> Oscillator::render() const {
    if (frequency_ >= sampleRate_ / 2.0f)
        std::cerr << "Warning: " << frequency_ << " Hz exceeds Nyquist limit.\n";

    uint32_t numSamples = static_cast<uint32_t>(sampleRate_ * duration_);
    std::vector<int16_t> samples(numSamples);

    for (uint32_t i = 0; i < numSamples; ++i) {
        float t     = static_cast<float>(i) / sampleRate_;
        float phase = std::fmod(t * frequency_, 1.0f);
        float value = std::clamp(shapeFunction(phase), -1.0f, 1.0f);
        float env   = adsr_.evaluate(t, duration_);
        samples[i]  = static_cast<int16_t>(amplitude_ * env * 32767.0f * value);
    }
    return samples;
}

std::vector<int16_t> Oscillator::render(float freq, float dur,
                                         uint32_t sr, float amp,
                                         ADSR adsr, Shape shape) {
    return setFrequency(freq).setDuration(dur).setSampleRate(sr)
                             .setAmplitude(amp).setEnvelope(adsr)
                             .setShape(shape).render();
}