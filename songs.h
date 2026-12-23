#pragma once
#include <opxy/core/Types.hpp>

// What each bird sings. A chirp is one gesture of pitch and loudness, a phrase
// is sixteen chirps in order. Pitch 0 is the key played, moved up by the
// bird's octaves, so a gesture that dwells near 0 sounds in tune.
namespace chirp {
// One corner of a gesture. The engine rounds the corners off, as muscle does.
struct Corner {
    opxy::u8 at;     // 0 to 255 through the chirp
    opxy::i8 pitch;  // eighths of a semitone from the key
    opxy::u8 level;  // 0 to 100
};
constexpr Corner corner(int at, double semitones, int level) {
    const double eighths = semitones * 8;
    return {static_cast<opxy::u8>(at), static_cast<opxy::i8>(eighths < 0 ? eighths - 0.5 : eighths + 0.5),
            static_cast<opxy::u8>(level)};
}
const unsigned kCorners = 8, kGestures = 4, kPhrase = 16, kBirdCount = 8;

struct Gesture {
    opxy::u16 length, gap;    // milliseconds: the chirp, then the silence after it
    opxy::u8 flutter;         // Hz, a fast wobble of the pitch
    opxy::u8 flutter_depth;   // eighths of a semitone
    Corner corners[kCorners]; // the first at 0 and the last used at 255
};
struct Bird {
    opxy::u8 octaves;         // above the key
    opxy::i8 drift;           // eighths of a semitone each chirp of a phrase steps by
    opxy::u8 level;           // 0 to 100, evening out the birds' loudness
    opxy::u8 rough;           // Hz, how fast Rasp's buzz beats
    opxy::u8 fancy;           // of 256, how often it swaps one chirp for another
    opxy::i32 apart;          // the second source's distance, Q16 octaves
    // At Rasp 0, against a whistle of 4096: the octave, the twelfth, the
    // second source and the breath.
    opxy::u16 octave, twelfth, second, breath;
    Gesture gestures[kGestures];
    opxy::u8 phrase[kPhrase]; // gestures in order; the last eight are the trill
};
constexpr opxy::i32 octaves(double semitones) {
    return static_cast<opxy::i32>(semitones * 65536 / 12);
}

#define C corner
constexpr Bird kBirds[kBirdCount] = {
    // Wren: a burst of tiny steep sweeps that spills into a rattle.
    {3, 0, 92, 128, 50, octaves(7.3), 80, 15, 0, 90,
     {{58, 22, 0, 0, {C(0, 8, 0), C(28, 7.5, 100), C(130, 0, 95), C(210, -5, 60), C(255, -6, 0)}},
      {52, 18, 0, 0, {C(0, -5, 0), C(60, 0, 70), C(120, 8, 100), C(190, 1, 80), C(255, -5, 0)}},
      {92, 30, 0, 0, {C(0, -7, 0), C(50, -6, 80), C(110, 3, 55), C(160, 0, 100), C(255, 9, 0)}},
      {36, 17, 0, 0, {C(0, 6, 0), C(60, 4, 100), C(200, -4, 70), C(255, -5, 0)}}},
     {0, 1, 0, 2, 0, 1, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3}},
    // Finch: a run of bright downward chips, dropping as it goes, then a flourish.
    {3, -3, 95, 110, 0, octaves(5.4), 110, 25, 0, 70,
     {{72, 62, 0, 0, {C(0, 10, 0), C(20, 9, 90), C(90, 0, 100), C(200, -4, 65), C(255, -5, 0)}},
      {82, 36, 0, 0, {C(0, 4, 0), C(40, 5, 100), C(150, -3, 80), C(255, -7, 0)}},
      {200, 80, 0, 0, {C(0, -5, 0), C(30, 2, 80), C(80, 9, 100), C(130, -2, 55), C(180, 4, 90), C(255, -8, 0)}},
      {46, 26, 0, 0, {C(0, 7, 0), C(40, 6, 100), C(170, -2, 80), C(255, -5, 0)}}},
     {0, 0, 0, 1, 1, 1, 2, 0, 3, 3, 3, 3, 3, 3, 3, 3}},
    // Lark: an unbroken tumble of small notes, zigzags and shivers.
    {3, 1, 88, 140, 90, octaves(8.6), 70, 12, 0, 80,
     {{64, 16, 0, 0, {C(0, 0, 0), C(50, 6, 90), C(110, -3, 70), C(170, 5, 100), C(255, -1, 0)}},
      {48, 20, 0, 0, {C(0, -3, 0), C(80, -1, 80), C(200, 5, 100), C(255, 6, 0)}},
      {120, 26, 46, 20, {C(0, 1, 0), C(40, 1, 90), C(200, 2, 100), C(255, 1, 0)}},
      {30, 20, 0, 0, {C(0, 5, 0), C(60, 4, 100), C(200, 1, 80), C(255, 0, 0)}}},
     {0, 1, 1, 2, 3, 3, 0, 1, 3, 3, 1, 3, 3, 1, 3, 3}},
    // Robin: round, rolling notes that rise and fall like easy speech.
    {3, 0, 100, 96, 64, octaves(4.4), 170, 40, 0, 60,
     {{190, 60, 0, 0, {C(0, -2, 0), C(40, -1, 70), C(110, 4, 100), C(170, 0, 85), C(255, -4, 0)}},
      {150, 88, 0, 0, {C(0, 3, 0), C(40, 4, 90), C(90, -3, 55), C(150, 0, 100), C(255, 4, 0)}},
      {170, 210, 24, 4, {C(0, -5, 0), C(60, -3, 90), C(170, 0, 100), C(255, 5, 0)}},
      {66, 40, 0, 0, {C(0, -3, 0), C(60, 2, 100), C(170, 0, 90), C(255, -4, 0)}}},
     {0, 1, 0, 2, 1, 0, 2, 0, 3, 3, 3, 3, 3, 3, 3, 3}},
    // Piha: long clear whistles that slide from note to note.
    {3, 0, 90, 84, 0, octaves(3.6), 60, 0, 0, 40,
     {{620, 240, 0, 0, {C(0, -0.5, 0), C(18, 0, 75), C(84, 0.3, 100), C(108, -4, 45), C(130, -4, 60), C(165, -0.5, 85), C(225, 3, 95), C(255, 3.5, 0)}},
      {480, 300, 0, 0, {C(0, 1, 0), C(20, 2, 90), C(100, 1.5, 100), C(190, -4, 75), C(255, -6, 0)}},
      {260, 130, 0, 0, {C(0, -4, 0), C(40, -3, 80), C(150, 0, 100), C(225, 0, 85), C(255, -0.5, 0)}},
      {78, 44, 0, 0, {C(0, -2, 0), C(60, 0, 100), C(180, 1, 90), C(255, -2, 0)}}},
     {0, 1, 0, 2, 2, 1, 2, 0, 3, 3, 3, 3, 3, 3, 3, 3}},
    // Veery: two voices at once, fluttering down a spiral.
    {3, -8, 100, 74, 30, octaves(5.3), 90, 15, 2500, 70,
     {{270, 28, 30, 14, {C(0, 5, 0), C(36, 5, 80), C(140, 1, 100), C(230, -2, 80), C(255, -4, 0)}},
      {210, 36, 34, 12, {C(0, 1, 0), C(40, 2, 90), C(180, -3, 100), C(255, -6, 0)}},
      {150, 40, 0, 0, {C(0, -4, 0), C(60, 0, 95), C(200, 0, 90), C(255, 2, 0)}},
      {62, 26, 0, 0, {C(0, 3, 0), C(60, 4, 100), C(190, -3, 90), C(255, -5, 0)}}},
     {0, 0, 1, 0, 1, 1, 0, 2, 3, 3, 3, 3, 3, 3, 3, 3}},
    // Cuckoo: two hollow notes a third apart; its fast call is a bubbling laugh.
    {1, 0, 100, 60, 0, octaves(12.2), 240, 70, 0, 130,
     {{640, 420, 0, 0, {C(0, 3.5, 0), C(14, 4, 92), C(74, 4.2, 100), C(98, 3.6, 0), C(122, 0, 0), C(142, 0, 95), C(222, 0, 90), C(255, -0.5, 0)}},
      {150, 105, 0, 0, {C(0, 3, 0), C(40, 4, 100), C(180, 4, 90), C(255, 3, 0)}},
      {230, 160, 0, 0, {C(0, -0.7, 0), C(30, 0, 95), C(200, 0, 90), C(255, -0.7, 0)}},
      {74, 42, 0, 0, {C(0, 5, 0), C(60, 6, 100), C(200, 1, 80), C(255, 0, 0)}}},
     {0, 0, 1, 2, 0, 1, 1, 2, 3, 3, 3, 3, 3, 3, 3, 3}},
    // Owl: soft low hoots with air in them; its fast call is a falling whinny.
    {0, -5, 100, 38, 0, octaves(7.1), 480, 130, 0, 420,
     {{540, 260, 7, 2, {C(0, -1.5, 0), C(46, 0, 88), C(190, 0.2, 100), C(255, -2, 0)}},
      {170, 92, 0, 0, {C(0, -1, 0), C(70, 0.3, 90), C(170, 0, 88), C(255, -1.5, 0)}},
      {330, 200, 9, 3, {C(0, -3, 0), C(80, 0, 90), C(170, 0.5, 100), C(255, -3, 0)}},
      {72, 46, 0, 0, {C(0, 0, 0), C(70, 1, 100), C(190, 0, 90), C(255, -2, 0)}}},
     {0, 1, 1, 0, 2, 1, 1, 0, 3, 3, 3, 3, 3, 3, 3, 3}},
};
#undef C

// Every gesture starts at 0, runs forward and ends at 255.
constexpr bool well_formed() {
    for (const Bird& bird : kBirds) {
        for (const Gesture& gesture : bird.gestures) {
            unsigned last = 0;
            if (gesture.corners[0].at || gesture.corners[0].level) return false;
            while (last + 1 < kCorners && gesture.corners[last].at != 255) {
                if (gesture.corners[last + 1].at <= gesture.corners[last].at) return false;
                ++last;
            }
            if (gesture.corners[last].at != 255 || gesture.corners[last].level) return false;
        }
        for (opxy::u8 g : bird.phrase)
            if (g >= kGestures) return false;
    }
    return true;
}
static_assert(well_formed(), "a gesture's corners run from 0 to 255, silent at both ends");
}
