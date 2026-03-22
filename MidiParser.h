#pragma once
#include <string>
#include <vector>
#include <cstdint>

struct MidiEvent {
    uint32_t tick;       // absolute tick time
    uint8_t  type;       // 0x80=noteOff 0x90=noteOn 0xFF=meta etc.
    uint8_t  channel;    // 0-15
    uint8_t  data1;      // note number
    uint8_t  data2;      // velocity
    // Meta event data (for tempo)
    uint32_t metaValue;
};

struct MidiTrack {
    std::vector<MidiEvent> events;
};

struct MidiFile {
    uint16_t format;
    uint16_t ticksPerQuarter;
    std::vector<MidiTrack> tracks;
};

class MidiParser {
public:
    static MidiFile parse(const std::string& path);

private:
    static uint32_t readVarLen(const std::vector<uint8_t>& data, size_t& pos);
    static uint32_t readBE32(const std::vector<uint8_t>& data, size_t pos);
    static uint16_t readBE16(const std::vector<uint8_t>& data, size_t pos);
};