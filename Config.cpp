#include "Config.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>

static Oscillator::Shape parseShape(const std::string& s) {
    if (s == "square")   return Oscillator::Shape::Square;
    if (s == "sawtooth") return Oscillator::Shape::Sawtooth;
    if (s == "triangle") return Oscillator::Shape::Triangle;
    if (s == "pwm")      return Oscillator::Shape::PWM;
    return Oscillator::Shape::Sine;
}

static ADSR parseADSR(const std::string& s) {
    if (s == "organ") return ADSRPresets::organ();
    if (s == "pad")   return ADSRPresets::pad();
    if (s == "pluck") return ADSRPresets::pluck();
    if (s == "drums") return ADSRPresets::drums();
    return ADSRPresets::piano();
}

static std::vector<std::string> splitComma(const std::string& s) {
    std::vector<std::string> out;
    std::stringstream ss(s);
    std::string token;
    while (std::getline(ss, token, ',')) out.push_back(token);
    return out;
}

SynthConfig SynthConfig::load(const std::string& path) {
    SynthConfig cfg;
    std::ifstream file(path);
    if (!file) {
        std::cerr << "Warning: could not open config file " << path
                  << ", using defaults.\n";
        return cfg;
    }

    std::string line;
    while (std::getline(file, line)) {
        // Strip comments
        if (auto pos = line.find('#'); pos != std::string::npos)
            line = line.substr(0, pos);

        std::istringstream ss(line);
        std::string key;
        if (!(ss >> key)) continue;

        if (key == "channel") {
            int ch; ss >> ch;
            ChannelConfig cc;
            std::string token;
            while (ss >> token) {
                if      (token == "shape")   { std::string v; ss >> v; cc.shape   = parseShape(v); }
                else if (token == "adsr")    { std::string v; ss >> v; cc.adsr    = parseADSR(v);  }
                else if (token == "effects") { std::string v; ss >> v; cc.effects = splitComma(v); }
            }
            cfg.channels[ch] = cc;
        } else if (key == "bpm") {
            ss >> cfg.bpm;
        } else if (key == "output_folder") {
            ss >> cfg.outputFolder;
        }
    }
    return cfg;
}