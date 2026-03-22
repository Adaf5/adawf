#pragma once
#include "Envelope.h"
#include <cstdint>
#include <vector>
#include <functional>

class Oscillator {
public:
    enum class Shape { Sine, Square, Sawtooth, Triangle, PWM };

    Oscillator& setShape(Shape s);
    Oscillator& setFrequency(float hz);
    Oscillator& setDuration(float seconds);
    Oscillator& setSampleRate(uint32_t sr);
    Oscillator& setAmplitude(float amp);
    Oscillator& setEnvelope(ADSR adsr);
    Oscillator& setDutyCycle(float duty);   // PWM only

    std::vector<int16_t> render() const;

    // Convenience: render with all params at once
    std::vector<int16_t> render(float freq, float dur,
                                 uint32_t sr, float amp,
                                 ADSR adsr, Shape shape = Shape::Sine) ;

private:
    Shape    shape_      = Shape::Sine;
    float    frequency_  = 440.0f;
    float    duration_   = 1.0f;
    uint32_t sampleRate_ = 44100;
    float    amplitude_  = 0.5f;
    float    dutyCycle_  = 0.5f;
    ADSR     adsr_       = ADSRPresets::organ();

    float shapeFunction(float phase) const;
};