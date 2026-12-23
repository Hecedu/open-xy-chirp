// Draws Chirp's screen on the host: controls and sound in, a frame out.
#pragma once
#include "../display.cpp"
#include <cmath>

struct Screen {
    struct Raw : opxy::draw::Input {
        opxy::u32 audio_words[1];
        opxy::u32 audio_count;
    } raw{};
    chirp::DisplayState state{};
    chirp::Frame frame{};
    Screen() {
        raw.audio_count = 1;
        set(3, 0.4, 0.5, 0);
        display_reset(state);
    }
    void set(int bird, double song, double swoop, double rasp) {
        const double values[4] = {(bird + 0.5) / 8, song, swoop, rasp};
        for (int i = 0; i < 4; ++i) {
            raw.parameters[i] = raw.slots[i] = static_cast<opxy::i32>(std::llround(values[i] * 2147483647.0));
            raw.shown[i] = static_cast<opxy::u8>(i);
        }
    }
    // One frame, `seconds` after the last, having heard sound at `loud` percent.
    void draw(double seconds, int loud = 0) {
        raw.elapsed = static_cast<opxy::i32>(seconds * 1024);
        raw.audio_words[0] = loud ? static_cast<opxy::u32>(loud * 20) | 20u << 16 : 0;
        const opxy::SynthScreenInput input(raw, false, opxy::ScreenAudio::read<1>(raw), {}, {});
        chirp::display(state, input, frame);
    }
    // Past the entrance.
    void arrive(int loud = 0) {
        for (int i = 0; i < 12; ++i) draw(0.03, loud);
    }
    void settle(int loud = 0) {
        for (int i = 0; i < 60; ++i) draw(0.03, loud);
    }
};
