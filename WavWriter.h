#pragma once
#include <cstdint>
#include <string>
#include <vector>

class WavWriter {
public:
    static void write(const std::string& filename,
                      const std::vector<int16_t>& samples,
                      uint32_t sampleRate);
private:
    struct Header {
        char     riffId[4]   = {'R','I','F','F'};
        uint32_t riffSize;
        char     waveId[4]   = {'W','A','V','E'};
        char     fmtId[4]    = {'f','m','t',' '};
        uint32_t fmtSize     = 16;
        uint16_t audioFormat = 1;
        uint16_t numChannels;
        uint32_t sampleRate;
        uint32_t byteRate;
        uint16_t blockAlign;
        uint16_t bitsPerSample;
        char     dataId[4]   = {'d','a','t','a'};
        uint32_t dataSize;
    };
};