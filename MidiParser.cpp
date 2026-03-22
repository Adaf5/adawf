#include "MidiParser.h"
#include <fstream>
#include <stdexcept>
#include <iostream>

uint32_t MidiParser::readBE32(const std::vector<uint8_t>& d, size_t p) {
    return (uint32_t(d[p])<<24)|(uint32_t(d[p+1])<<16)|(uint32_t(d[p+2])<<8)|uint32_t(d[p+3]);
}

uint16_t MidiParser::readBE16(const std::vector<uint8_t>& d, size_t p) {
    return (uint16_t(d[p])<<8)|uint16_t(d[p+1]);
}

uint32_t MidiParser::readVarLen(const std::vector<uint8_t>& data, size_t& pos) {
    uint32_t value = 0;
    uint8_t byte;
    do {
        if (pos >= data.size()) throw std::runtime_error("Unexpected EOF in varlen");
        byte  = data[pos++];
        value = (value << 7) | (byte & 0x7F);
    } while (byte & 0x80);
    return value;
}

MidiFile MidiParser::parse(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("Cannot open MIDI file: " + path);

    std::vector<uint8_t> data(
        (std::istreambuf_iterator<char>(file)),
         std::istreambuf_iterator<char>()
    );

    if (data.size() < 14 ||
        data[0]!='M'||data[1]!='T'||data[2]!='h'||data[3]!='d')
        throw std::runtime_error("Not a valid MIDI file");

    MidiFile midi;
    size_t pos = 8;

    midi.format          = readBE16(data, pos); pos += 2;
    uint16_t numTracks   = readBE16(data, pos); pos += 2;
    midi.ticksPerQuarter = readBE16(data, pos); pos += 2;

    // ───────────────────────────────────────────────
    for (uint16_t t = 0; t < numTracks; ++t) {

        if (pos + 8 > data.size()) break;

        if (data[pos]!='M'||data[pos+1]!='T'||data[pos+2]!='r'||data[pos+3]!='k') {
            std::cerr << "Invalid track header at " << pos << "\n";
            break;
        }

        pos += 4;
        uint32_t trackLen = readBE32(data, pos); pos += 4;
        size_t trackEnd = pos + trackLen;

        MidiTrack track;
        uint32_t absTick = 0;
        uint8_t lastStatus = 0;

        while (pos < trackEnd) {

            //the good ol dt
            uint32_t delta = readVarLen(data, pos);
            absTick += delta;

            if (pos >= trackEnd) break;

            uint8_t statusByte;
            uint8_t peek = data[pos];

            //STATUS CHECKER
            if (peek & 0x80) {
                statusByte = peek;
                pos++;

                if (statusByte < 0xF0)
                    lastStatus = statusByte;
                else
                    lastStatus = 0; //CANEL RUNNING STATUS OR YOU FUCKING DIE
            } else {
                //running status
                if (lastStatus == 0) {
                    std::cerr << "Invalid running status at pos " << pos << "\n";
                    break;
                }
                statusByte = lastStatus;
            }

            //meta ev
            if (statusByte == 0xFF) {
                if (pos >= trackEnd) break;

                uint8_t metaType = data[pos++];
                uint32_t metaLen = readVarLen(data, pos);

                if (pos + metaLen > trackEnd) break;

                if (metaType == 0x51 && metaLen == 3) {
                    MidiEvent ev{};
                    ev.tick      = absTick;
                    ev.type      = 0xFF;
                    ev.data1     = metaType;
                    ev.metaValue = (data[pos]<<16)|(data[pos+1]<<8)|data[pos+2];
                    track.events.push_back(ev);
                }

                pos += metaLen;
                continue;
            }

            //sys exit
            if (statusByte == 0xF0 || statusByte == 0xF7) {
                uint32_t len = readVarLen(data, pos);
                pos += len;
                continue;
            }

            //channel
            uint8_t type    = statusByte & 0xF0;
            uint8_t channel = statusByte & 0x0F;

            MidiEvent ev{};
            ev.tick    = absTick;
            ev.channel = channel;

            if (type == 0x80 || type == 0x90) {
                if (pos + 1 >= trackEnd) break;

                uint8_t note = data[pos++];
                uint8_t vel  = data[pos++];

                ev.data1 = note;
                ev.data2 = vel;
                ev.type  = (type == 0x90 && vel > 0) ? 0x90 : 0x80;

                track.events.push_back(ev);
            }
            else if (type == 0xA0 || type == 0xB0 || type == 0xE0) {
                if (pos + 1 >= trackEnd) break;
                pos += 2;
            }
            else if (type == 0xC0 || type == 0xD0) {
                if (pos >= trackEnd) break;
                pos += 1;
            }
            else {
                std::cerr << "Unknown status 0x"
                          << std::hex << (int)statusByte
                          << std::dec << " at pos " << pos << "\n";
                break;
            }
        }

        pos = trackEnd;
        midi.tracks.push_back(track);
    }

    return midi;
}