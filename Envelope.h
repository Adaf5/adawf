#pragma once

struct ADSR {
    float attack;
    float decay;
    float sustain;
    float release;

    float evaluate(float t, float duration) const;
};

namespace ADSRPresets {
    ADSR organ();
    ADSR piano();
    ADSR pad();
    ADSR pluck();
    ADSR drums();
}