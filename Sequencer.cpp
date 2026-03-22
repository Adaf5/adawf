#include "Sequencer.h"
#include "Notes.h"
#include <algorithm>
#include <cmath>

Sequencer& Sequencer::setSampleRate(uint32_t sr) { sampleRate_ = sr; return *this; }
Sequencer& Sequencer::setOscillator(Oscillator o){ osc_ = o;         return *this; }
Sequencer& Sequencer::clear()                    { notes_.clear();   return *this; }

Sequencer& Sequencer::addNote(float frequency, float duration) {
    notes_.push_back({frequency, duration});
    return *this;
}

Sequencer& Sequencer::addNote(const std::string& name, float duration) {
    return addNote(note(name), duration);
}

Sequencer& Sequencer::addRest(float duration) {
    return addNote(REST, duration);
}

std::vector<int16_t> Sequencer::render() {
    std::vector<int16_t> output;
    for (const auto& n : notes_) {
        std::vector<int16_t> chunk;
        if (n.frequency <= 0.0f) {
            chunk.assign(static_cast<size_t>(sampleRate_ * n.duration), 0);
        } else {
            chunk = osc_
                .setFrequency(n.frequency)
                .setDuration(n.duration)
                .setSampleRate(sampleRate_)
                .render();
        }
        output.insert(output.end(), chunk.begin(), chunk.end());
    }
    return output;
}

std::vector<int16_t> Sequencer::mix(const std::vector<int16_t>& a,
                                     const std::vector<int16_t>& b) {
    size_t len = std::max(a.size(), b.size());
    std::vector<int32_t> mixed(len, 0);

    for (size_t i = 0; i < a.size(); ++i) mixed[i] += a[i];
    for (size_t i = 0; i < b.size(); ++i) mixed[i] += b[i];

    int32_t peak = std::abs(*std::max_element(mixed.begin(), mixed.end(),
        [](int32_t x, int32_t y){ return std::abs(x) < std::abs(y); }));
    float scale = peak > 32767 ? 32767.0f / peak : 1.0f;

    std::vector<int16_t> out(len);
    for (size_t i = 0; i < len; ++i)
        out[i] = static_cast<int16_t>(mixed[i] * scale);
    return out;
}