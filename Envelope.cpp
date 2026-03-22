#include "Envelope.h"

float ADSR::evaluate(float t, float duration) const {
    float releaseStart = duration - release;

    if (t < attack)
        return t / attack;
    if (t < attack + decay)
        return 1.0f - ((t - attack) / decay) * (1.0f - sustain);
    if (t < releaseStart)
        return sustain;
    if (t < duration)
        return sustain * (1.0f - (t - releaseStart) / release);
    return 0.0f;
}

ADSR ADSRPresets::organ() { return {0.01f,  0.0f,  1.0f, 0.01f}; }
ADSR ADSRPresets::piano() { return {0.005f, 0.3f,  0.4f, 0.4f };  }
ADSR ADSRPresets::pad()   { return {0.4f,   0.2f,  0.7f, 0.6f };  }
ADSR ADSRPresets::pluck() { return {0.001f, 0.3f,  0.0f, 0.1f };  }
ADSR ADSRPresets::drums() { return {0.001f, 0.05f, 0.0f, 0.05f};  }