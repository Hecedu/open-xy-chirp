#pragma once
#include <opxy/ui/Drawing.hpp>
#include <opxy/ui/MachineScreen.hpp>
#include <opxy_generated/chirp/parameters.hpp>

namespace chirp {
// What is drawn, easing towards the controls. Q10 unless noted.
struct DisplayState {
    opxy::i32 bird;     // the one on the branch, 0 to 7
    opxy::i32 jump;     // time since it jumped off for another, which then jumps in; 0 at rest
    opxy::i32 song, swoop, rasp;
    opxy::i32 mouth;    // how far the beak is open
    opxy::i32 age;      // since the page or track was opened, until the entrance ends
    opxy::u32 track, drawn;
    opxy::u32 key;      // the outlines' geometry key
};
}
