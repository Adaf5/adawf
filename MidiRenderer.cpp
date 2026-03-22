#include "MidiRenderer.h"
#include "Sequencer.h"
#include <cmath>
#include <algorithm>
#include <iostream>
#include <map>

MidiRenderer::MidiRenderer(uint32_t sampleRate, const SynthConfig& config)
    : sampleRate_(sampleRate), config_(config) {}

float MidiRenderer::midiNoteToFreq(uint8_t note) {
    return 440.0f * std::pow(2.0f, (note - 69) / 12.0f);
}

std::vector<int16_t> MidiRenderer::render(const MidiFile& midi) {
    //merge events and stuff
    std::vector<MidiEvent> allEvents;
    for (const auto& track : midi.tracks)
        allEvents.insert(allEvents.end(), track.events.begin(), track.events.end());
    std::sort(allEvents.begin(), allEvents.end(),
        [](const MidiEvent& a, const MidiEvent& b){ return a.tick < b.tick; });

    //GLOBAL BULLSHIT
    uint32_t defaultTempo = 500000;
    bool foundTempo = false;
    for (const auto& ev : allEvents) {
        if (ev.type == 0xFF && ev.data1 == 0x51) {
            defaultTempo = ev.metaValue;
            foundTempo = true;
            break;
        }
    }
    if (!foundTempo && config_.bpm > 0)
        defaultTempo = static_cast<uint32_t>(60000000.0f / config_.bpm);

    // Full tempo map for mid-song tempo changes: {tick, usPerQuarter}
    std::vector<std::pair<uint32_t, uint32_t>> tempoMap;
    tempoMap.push_back({0, defaultTempo});
    for (const auto& ev : allEvents)
        if (ev.type == 0xFF && ev.data1 == 0x51)
            tempoMap.push_back({ev.tick, ev.metaValue});
    std::sort(tempoMap.begin(), tempoMap.end());

    // ── Tick → seconds using tempo map ──────────────────────────────
    auto tickToSeconds = [&](uint32_t tick) -> float {
        float    seconds   = 0.0f;
        uint32_t prevTick  = 0;
        uint32_t prevTempo = tempoMap[0].second;
        for (size_t i = 1; i < tempoMap.size() && tempoMap[i].first <= tick; ++i) {
            seconds   += (tempoMap[i].first - prevTick)
                         * (prevTempo / 1000000.0f) / midi.ticksPerQuarter;
            prevTick   = tempoMap[i].first;
            prevTempo  = tempoMap[i].second;
        }
        seconds += (tick - prevTick) * (prevTempo / 1000000.0f) / midi.ticksPerQuarter;
        return seconds;
    };

    // ── Allocate buffers ─────────────────────────────────────────────
    uint32_t lastTick = 0;
    for (const auto& ev : allEvents) lastTick = std::max(lastTick, ev.tick);

    float  totalDuration = tickToSeconds(lastTick) + 4.0f;  // +4s tail
    size_t totalSamples  = static_cast<size_t>(totalDuration * sampleRate_);

    std::map<int, std::vector<int32_t>> channelBuffers;
    for (int ch = 0; ch < 16; ++ch)
        channelBuffers[ch].assign(totalSamples, 0);

    // activeNotes: channel -> note -> {startSample, velocity}
    std::map<int, std::map<uint8_t, std::pair<size_t, uint8_t>>> activeNotes;

    // ── Note render lambda ───────────────────────────────────────────
    auto renderNote = [&](int ch, uint8_t midiNote, size_t startSample,
                          size_t endSample, uint8_t velocity) {
        float duration = static_cast<float>(endSample - startSample) / sampleRate_;
        if (duration <= 0.0f) return;

        ChannelConfig cc;
        if (config_.channels.count(ch + 1))
            cc = config_.channels.at(ch + 1);

        Oscillator osc;
        auto chunk = osc
            .setShape(cc.shape)
            .setFrequency(midiNoteToFreq(midiNote))
            .setDuration(duration)
            .setSampleRate(sampleRate_)
            .setAmplitude(0.5f * (velocity / 127.0f))
            .setEnvelope(cc.adsr)
            .render();

        auto& buf = channelBuffers[ch];
        for (size_t i = 0; i < chunk.size() && startSample + i < buf.size(); ++i)
            buf[startSample + i] += chunk[i];
    };

    // ── Process events ───────────────────────────────────────────────
    for (const auto& ev : allEvents) {
        if (ev.type == 0xFF) continue;   // meta events handled via tempo map

        int    ch          = ev.channel;
        size_t eventSample = static_cast<size_t>(tickToSeconds(ev.tick) * sampleRate_);

        if (ev.type == 0x90) {
            activeNotes[ch][ev.data1] = {eventSample, ev.data2};

        } else if (ev.type == 0x80) {
            auto& notes = activeNotes[ch];
            if (notes.find(ev.data1) == notes.end()) continue;

            auto [startSample, velocity] = notes[ev.data1];
            notes.erase(ev.data1);
            renderNote(ch, ev.data1, startSample, eventSample, velocity);
        }
    }

    // ── Flush notes still active at end of file ──────────────────────
    // Gives them a duration of one quarter note past the last event
    uint32_t lastTempo   = tempoMap.back().second;
    float    quarterNote = lastTempo / 1000000.0f;
    for (auto& [ch, notes] : activeNotes) {
        for (auto& [midiNote, noteInfo] : notes) {
            auto [startSample, velocity] = noteInfo;
            size_t endSample = static_cast<size_t>(
                (tickToSeconds(lastTick) + quarterNote) * sampleRate_);
            renderNote(ch, midiNote, startSample, endSample, velocity);
        }
    }

    // ── Apply effects per channel ────────────────────────────────────
    std::vector<std::vector<int16_t>> finalChannels;
    for (int ch = 0; ch < 16; ++ch) {
        auto& buf = channelBuffers[ch];
        bool silent = std::all_of(buf.begin(), buf.end(), [](int32_t v){ return v == 0; });
        if (silent) continue;

        std::vector<int16_t> chSamples(buf.size());
        for (size_t i = 0; i < buf.size(); ++i)
            chSamples[i] = static_cast<int16_t>(std::clamp(buf[i], -32767, 32767));

        if (config_.channels.count(ch + 1))
            for (const auto& fx : config_.channels.at(ch + 1).effects)
                chSamples = Effects::apply(chSamples, fx, sampleRate_);

        finalChannels.push_back(chSamples);
    }

    return mixChannels(finalChannels);
}

std::vector<int16_t> MidiRenderer::mixChannels(
    const std::vector<std::vector<int16_t>>& channels
) {
    if (channels.empty()) return {};

    size_t len = 0;
    for (const auto& ch : channels) len = std::max(len, ch.size());

    std::vector<int32_t> mixed(len, 0);
    for (const auto& ch : channels)
        for (size_t i = 0; i < ch.size(); ++i)
            mixed[i] += ch[i];

    int32_t peak = 0;
    for (auto v : mixed) peak = std::max(peak, std::abs(v));
    float scale = peak > 32767 ? 32767.0f / peak : 1.0f;

    std::vector<int16_t> out(len);
    for (size_t i = 0; i < len; ++i)
        out[i] = static_cast<int16_t>(mixed[i] * scale);
    return out;
}