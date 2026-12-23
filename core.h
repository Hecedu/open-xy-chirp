#pragma once
#include <opxy/hardware/AudioFormat.hpp>

namespace chirp {
// How the sources are mixed, Q15.
struct Mix {
    opxy::i32 whistle, octave, twelfth, second;
};
struct Voice {
    opxy::u32 seed;
    // Where the song is.
    opxy::u32 fresh;       // 1 until the note's first block
    opxy::u32 begun;       // chirps begun since the note started
    opxy::u32 released;
    opxy::u32 singing;     // inside a chirp, rather than between two
    opxy::u32 rest;        // ticks of silence left
    opxy::u32 index;       // the chirp's place in the phrase
    // The chirp being sung.
    opxy::u32 bird, gesture;   // its place in kBirds
    opxy::u32 position, step;  // through its 0..255, Q16
    opxy::u32 corner;          // the corner last passed
    opxy::u32 reciprocal;      // 65536 over the distance to the next corner
    opxy::i32 offset;          // pitch: drift and this chirp's own difference, eighths of a semitone Q4
    opxy::i32 loudness;        // this chirp's own level, Q15
    opxy::u32 flutter, flutter_step, rough;
    opxy::u32 inertia;         // how strongly this chirp's corners are rounded, a shift
    // Pitch and level as rounded off, twice each. Q16 octaves and Q15.
    opxy::i32 pitch[2], level[2];
    // The sound.
    opxy::u32 phase, second_phase;
    opxy::u32 increment, second_increment;
    opxy::i32 amplitude;   // Q31
    Mix mix;
};
// Counts notes, so that keys struck together sing differently.
struct Shared {
    opxy::u32 notes;
};
}
