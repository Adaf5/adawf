#include "WavWriter.h"
#include <fstream>
#include <iostream>

void WavWriter::write(const std::string& filename,
                      const std::vector<int16_t>& samples,
                      uint32_t sampleRate) {
    const uint16_t numChannels   = 1;
    const uint16_t bitsPerSample = 16;
    uint32_t dataSize = static_cast<uint32_t>(samples.size()) * (bitsPerSample / 8);

    Header h;
    h.numChannels   = numChannels;
    h.sampleRate    = sampleRate;
    h.bitsPerSample = bitsPerSample;
    h.byteRate      = sampleRate * numChannels * bitsPerSample / 8;
    h.blockAlign    = numChannels * bitsPerSample / 8;
    h.dataSize      = dataSize;
    h.riffSize      = 36 + dataSize;

    std::ofstream file(filename, std::ios::binary);
    if (!file) { std::cerr << "Error: could not open " << filename << "\n"; return; }

    file.write(reinterpret_cast<const char*>(&h), sizeof(h));
    file.write(reinterpret_cast<const char*>(samples.data()), dataSize);
    std::cout << "Written: " << filename << "\n";
}