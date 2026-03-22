#pragma once
#include <vector>
#include <cstdint>
#include <string>

class Effects {
public:
    // Reverb: simple feedback comb filter
    // roomSize [0,1], damping [0,1], wet [0,1]
    static std::vector<int16_t> reverb(
        const std::vector<int16_t>& input,
        uint32_t sampleRate,
        float roomSize = 0.6f,
        float damping  = 0.4f,
        float wet      = 0.4f
    );

    // Delay/Echo: repeat signal with decay
    // delaySeconds: time between echoes
    // feedback [0,1]: how much each echo decays
    // wet [0,1]: mix of dry/wet
    static std::vector<int16_t> delay(
        const std::vector<int16_t>& input,
        uint32_t sampleRate,
        float delaySeconds = 0.3f,
        float feedback     = 0.4f,
        float wet          = 0.4f
    );

    // Distortion: soft clip / waveshaping
    // drive [1, 100]: amount of distortion
    // wet [0,1]
    static std::vector<int16_t> distortion(
        const std::vector<int16_t>& input,
        float drive = 10.0f,
        float wet   = 0.8f
    );

    // Volume envelope: simple gain ramp in/out
    // gain [0, 2]
    static std::vector<int16_t> volume(
        const std::vector<int16_t>& input,
        float gain = 0.8f
    );

    // Apply a named effect with default params
    static std::vector<int16_t> apply(
        const std::vector<int16_t>& input,
        const std::string& effectName,
        uint32_t sampleRate
    );
};