#include "Effects.h"
#include <cmath>
#include <algorithm>
#include <numeric>

std::vector<int16_t> Effects::reverb(
    const std::vector<int16_t>& input,
    uint32_t sampleRate,
    float roomSize, float damping, float wet
) {
    // Multi-tap comb filter reverb
    const std::vector<float> delayTimes = {0.0297f, 0.0371f, 0.0411f, 0.0437f};
    std::vector<std::vector<float>> combs(delayTimes.size());

    for (size_t c = 0; c < delayTimes.size(); ++c) {
        combs[c].assign(static_cast<size_t>(sampleRate * delayTimes[c]), 0.0f);
    }

    std::vector<float> indices(delayTimes.size(), 0.0f);
    std::vector<float> filtered(delayTimes.size(), 0.0f);
    std::vector<float> output(input.size(), 0.0f);

    for (size_t i = 0; i < input.size(); ++i) {
        float in  = input[i] / 32767.0f;
        float sum = 0.0f;

        for (size_t c = 0; c < combs.size(); ++c) {
            size_t idx = static_cast<size_t>(indices[c]) % combs[c].size();
            float  s   = combs[c][idx];
            filtered[c]= s * (1.0f - damping) + filtered[c] * damping;
            combs[c][idx] = in + filtered[c] * roomSize;
            indices[c]++;
            sum += s;
        }

        output[i] = in * (1.0f - wet) + (sum / combs.size()) * wet;
    }

    // Normalise and convert
    float peak = *std::max_element(output.begin(), output.end(),
        [](float a, float b){ return std::abs(a) < std::abs(b); });
    float scale = std::abs(peak) > 1.0f ? 1.0f / std::abs(peak) : 1.0f;

    std::vector<int16_t> result(output.size());
    for (size_t i = 0; i < output.size(); ++i)
        result[i] = static_cast<int16_t>(std::clamp(output[i] * scale, -1.0f, 1.0f) * 32767.0f);
    return result;
}

std::vector<int16_t> Effects::delay(
    const std::vector<int16_t>& input,
    uint32_t sampleRate,
    float delaySeconds, float feedback, float wet
) {
    size_t delaySamples = static_cast<size_t>(sampleRate * delaySeconds);
    std::vector<float> buffer(input.size() + delaySamples, 0.0f);

    // Copy input into buffer
    for (size_t i = 0; i < input.size(); ++i)
        buffer[i] += input[i] / 32767.0f;

    // Propagate echoes
    for (size_t i = 0; i < input.size(); ++i) {
        float echo = buffer[i] * feedback;
        if (i + delaySamples < buffer.size())
            buffer[i + delaySamples] += echo;
    }

    // Mix dry/wet and convert back
    std::vector<int16_t> result(input.size());
    for (size_t i = 0; i < input.size(); ++i) {
        float dry = input[i] / 32767.0f;
        float mixed = dry * (1.0f - wet) + buffer[i] * wet;
        result[i] = static_cast<int16_t>(std::clamp(mixed, -1.0f, 1.0f) * 32767.0f);
    }
    return result;
}

std::vector<int16_t> Effects::distortion(
    const std::vector<int16_t>& input,
    float drive, float wet
) {
    std::vector<int16_t> result(input.size());
    for (size_t i = 0; i < input.size(); ++i) {
        float s   = input[i] / 32767.0f;
        float dry = s;
        // Soft clip via tanh waveshaping
        float dist = std::tanh(s * drive) / std::tanh(drive);
        float mixed = dry * (1.0f - wet) + dist * wet;
        result[i] = static_cast<int16_t>(std::clamp(mixed, -1.0f, 1.0f) * 32767.0f);
    }
    return result;
}

std::vector<int16_t> Effects::volume(
    const std::vector<int16_t>& input,
    float gain
) {
    std::vector<int16_t> result(input.size());
    for (size_t i = 0; i < input.size(); ++i)
        result[i] = static_cast<int16_t>(
            std::clamp(input[i] * gain, -32767.0f, 32767.0f));
    return result;
}

std::vector<int16_t> Effects::apply(
    const std::vector<int16_t>& input,
    const std::string& effectName,
    uint32_t sampleRate
) {
    if (effectName == "reverb")     return reverb(input, sampleRate);
    if (effectName == "delay")      return delay(input, sampleRate);
    if (effectName == "distortion") return distortion(input);
    if (effectName == "volume")     return volume(input);
    return input;
}