#include "WavWriter.h"
#include "Oscillator.h"
#include "Noise.h"
#include "Sequencer.h"
#include "Notes.h"
#include "Config.h"
#include "MidiParser.h"
#include "MidiRenderer.h"
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

//gatser
static void demoMelody(
    Sequencer& seq, Oscillator& osc,
    uint32_t sr, float beat,
    const std::string& outPath
) {
    seq.clear();
    seq.setSampleRate(sr).setOscillator(osc);
    seq
        .addNote("C5",  beat/4).addNote("C#5", beat/4)
        .addNote("G#5", beat/4).addNote("C#5", beat/4)
        .addNote("C5",  beat/4).addNote("C#5", beat/4)
        .addNote("G#5", beat/4).addNote("C#5", beat/4)
        .addNote("B4",  beat/4).addNote("C5",  beat/4)
        .addNote("G5",  beat/4).addNote("C5",  beat/4)
        .addNote("B4",  beat/4).addNote("C5",  beat/4)
        .addNote("G5",  beat/4).addNote("C5",  beat/4);
    WavWriter::write(outPath, seq.render(), sr);
}

int main(int argc, char* argv[]) {
    const uint32_t SR   = 44100;
    const float    BEAT = 1.2f;

    SynthConfig config = SynthConfig::load("config.txt");
    fs::create_directories(config.outputFolder);
    auto out = [&](const std::string& name) {
        return config.outputFolder + "/" + name;
    };

    //midi renddering
    if (argc > 1) {
        std::string midiPath = argv[1];
        std::cout << "Rendering MIDI: " << midiPath << "\n";
        try {
            MidiFile     midi     = MidiParser::parse(midiPath);
            MidiRenderer renderer(SR, config);
            auto         samples  = renderer.render(midi);
            std::string  outName  = fs::path(midiPath).stem().string() + ".wav";
            WavWriter::write(out(outName), samples, SR);
        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << "\n";
            return 1;
        }
        return 0;
    }

    Oscillator osc;
    Sequencer  seq;

    //Waveform examples
    osc.setAmplitude(0.5f).setSampleRate(SR).setEnvelope(ADSRPresets::piano());

    osc.setShape(Oscillator::Shape::Sine);
    demoMelody(seq, osc, SR, BEAT, out("wave_sine.wav"));

    osc.setShape(Oscillator::Shape::Square);
    demoMelody(seq, osc, SR, BEAT, out("wave_square.wav"));

    osc.setShape(Oscillator::Shape::Sawtooth);
    demoMelody(seq, osc, SR, BEAT, out("wave_sawtooth.wav"));

    osc.setShape(Oscillator::Shape::Triangle);
    demoMelody(seq, osc, SR, BEAT, out("wave_triangle.wav"));

    osc.setShape(Oscillator::Shape::PWM).setDutyCycle(0.25f);
    demoMelody(seq, osc, SR, BEAT, out("wave_pwm_25.wav"));

    osc.setDutyCycle(0.1f);
    demoMelody(seq, osc, SR, BEAT, out("wave_pwm_10.wav"));

    //ADSR examples
    osc.setShape(Oscillator::Shape::Sine).setAmplitude(0.5f);

    osc.setEnvelope(ADSRPresets::organ());
    demoMelody(seq, osc, SR, BEAT, out("adsr_organ.wav"));

    osc.setEnvelope(ADSRPresets::piano());
    demoMelody(seq, osc, SR, BEAT, out("adsr_piano.wav"));

    osc.setEnvelope(ADSRPresets::pad());
    demoMelody(seq, osc, SR, BEAT, out("adsr_pad.wav"));

    osc.setEnvelope(ADSRPresets::pluck());
    demoMelody(seq, osc, SR, BEAT, out("adsr_pluck.wav"));

    osc.setEnvelope(ADSRPresets::drums());
    demoMelody(seq, osc, SR, BEAT, out("adsr_drums.wav"));


    //Noise demos
    NoiseGenerator noise;
    noise.setDuration(3.0f).setSampleRate(SR).setAmplitude(0.3f);

    noise.setType(NoiseGenerator::Type::White).setEnvelope(ADSRPresets::organ());
    WavWriter::write(out("noise_white.wav"), noise.render(), SR);

    noise.setType(NoiseGenerator::Type::Pink).setEnvelope(ADSRPresets::pad());
    WavWriter::write(out("noise_pink.wav"), noise.render(), SR);

    noise.setType(NoiseGenerator::Type::Brown).setEnvelope(ADSRPresets::pad());
    WavWriter::write(out("noise_brown.wav"), noise.render(), SR);

    //Gaster

    osc.setShape(Oscillator::Shape::Square)
       .setAmplitude(0.3f)
       .setSampleRate(SR)
       .setEnvelope({0.0f, 0.0f, 0.3f, 2.5f});

    seq.clear();
    seq.setSampleRate(SR).setOscillator(osc);
    seq
        .addNote("C5",  BEAT/4).addNote("C#5", BEAT/4)
        .addNote("G#5", BEAT/4).addNote("C#5", BEAT/4)
        .addNote("C5",  BEAT/4).addNote("C#5", BEAT/4)
        .addNote("G#5", BEAT/4).addNote("C#5", BEAT/4)
        .addNote("B4",  BEAT/4).addNote("C5",  BEAT/4)
        .addNote("G5",  BEAT/4).addNote("C5",  BEAT/4)
        .addNote("B4",  BEAT/4).addNote("C5",  BEAT/4)
        .addNote("G5",  BEAT/4).addNote("C5",  BEAT/4);

    WavWriter::write(out("gaster.wav"), seq.render(), SR);
    std::cout << "  gaster.wav\n";

    std::cout << "\nAll outputs written to: " << config.outputFolder << "/\n";
    return 0;
}