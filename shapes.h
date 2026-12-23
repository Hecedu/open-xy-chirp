#pragma once
#include <opxy/core/Types.hpp>

// The eight birds as they are drawn, in the order of songs.h: facing left, in
// pixels from the feet, y down.
namespace chirp {
struct Spot { opxy::i16 x, y; };
const unsigned kKeys = 16;
struct Shape {
    // Round the bird: beak top, forehead, crown, nape, three down the back,
    // the rump, its end above and below, and under it, then vent, belly, two up the breast
    // and the throat. A smooth curve runs through them.
    Spot keys[kKeys];
    // The belly's inner line, from the throat down behind the wing to under the
    // tail; the owl's crosses its chest, below the beak.
    Spot belly[3];
    Spot shoulder, wingtip;
    opxy::i16 wing;              // the wing's width
    Spot beak;
    opxy::i16 bill, front;       // its size, percent, seen from the side, or from the front as the owl's is
    Spot eye, other;             // the owl shows both
    opxy::i16 eye_size, other_size;  // percent
    opxy::i16 perch;             // where on the screen it stands, x
    // Its tail, a fan of feathers: the root, where it points (tenths of a degree,
    // down from right), its length, a feather's width, percent, the fan's angle,
    // and how much shorter the outer feathers are, percent; below 0 it forks.
    Spot root;
    opxy::i16 points, length, feather, fan, taper;
};
const Shape kShapes[8] = {
    // Wren: tiny and round, tail cocked
    {{{-31, -47}, {-26, -56}, {-14, -61}, {-1, -57}, {11, -47}, {21, -38}, {28, -34}, {33, -39}, {42, -48}, {46, -46},
      {42, -27}, {29, -14}, {7, -7}, {-14, -12}, {-27, -26}, {-31, -40}},
     {{-18, -38}, {2, -28}, {26, -21}},
     {-6, -36}, {34, -26}, 17, {-29, -46}, 80, 0, {-20, -48}, {-20, -48}, 80, 0, 396,
     {36, -30}, -660, 42, 106, 200, 10},
    // Finch: compact, stout beak
    {{{-40, -67}, {-35, -79}, {-21, -86}, {-6, -81}, {8, -67}, {23, -51}, {37, -37}, {47, -29}, {62, -18}, {60, -14},
      {45, -14}, {27, -10}, {3, -8}, {-21, -15}, {-37, -36}, {-41, -58}},
     {{-24, -54}, {0, -38}, {28, -20}},
     {-9, -53}, {48, -23}, 25, {-38, -65}, 112, 0, {-26, -70}, {-26, -70}, 100, 0, 362,
     {43, -23}, 200, 55, 115, 90, -22},
    // Lark: upright, with a crest
    {{{-37, -84}, {-31, -94}, {-12, -104}, {-3, -91}, {8, -76}, {23, -56}, {37, -38}, {47, -28}, {60, -13}, {57, -9},
      {43, -13}, {27, -9}, {5, -8}, {-16, -17}, {-32, -42}, {-37, -74}},
     {{-21, -68}, {-2, -44}, {27, -19}},
     {-7, -62}, {48, -22}, 24, {-35, -81}, 105, 0, {-24, -85}, {-24, -85}, 95, 0, 376,
     {43, -22}, 340, 54, 115, 70, -6},
    // Robin: plump, full breast
    {{{-46, -79}, {-40, -92}, {-25, -99}, {-8, -93}, {9, -77}, {27, -57}, {43, -39}, {55, -29}, {69, -17}, {67, -13},
      {51, -14}, {31, -10}, {4, -9}, {-25, -17}, {-45, -42}, {-48, -68}},
     {{-29, -63}, {2, -42}, {32, -20}},
     {-10, -61}, {56, -24}, 29, {-44, -76}, 122, 0, {-30, -82}, {-30, -82}, 110, 0, 360,
     {50, -23}, 240, 62, 146, 80, 5},
    // Piha: slim and tall, long tail hanging
    {{{-32, -94}, {-28, -105}, {-11, -114}, {4, -103}, {16, -82}, {28, -58}, {37, -36}, {43, -24}, {50, -4}, {45, -1},
      {35, -10}, {23, -10}, {3, -10}, {-15, -23}, {-27, -52}, {-32, -83}},
     {{-18, -76}, {-1, -48}, {24, -18}},
     {-4, -70}, {44, -18}, 23, {-30, -91}, 110, 0, {-18, -96}, {-18, -96}, 95, 0, 388,
     {38, -20}, 600, 55, 120, 60, 14},
    // Veery: long and level
    {{{-54, -72}, {-48, -83}, {-33, -89}, {-16, -84}, {3, -71}, {24, -56}, {45, -41}, {59, -33}, {73, -25}, {73, -20},
      {55, -18}, {33, -11}, {4, -9}, {-26, -16}, {-48, -38}, {-55, -62}},
     {{-35, -58}, {0, -40}, {37, -21}},
     {-15, -57}, {62, -28}, 27, {-52, -69}, 125, 0, {-38, -75}, {-38, -75}, 105, 0, 350,
     {54, -26}, 110, 64, 137, 80, 10},
    // Cuckoo: big, with a long level tail
    {{{-64, -86}, {-58, -98}, {-41, -104}, {-22, -98}, {-1, -84}, {23, -70}, {46, -56}, {62, -48}, {82, -40}, {82, -35},
      {62, -29}, {36, -17}, {2, -11}, {-32, -20}, {-57, -47}, {-65, -76}},
     {{-42, -70}, {0, -50}, {40, -28}},
     {-18, -68}, {74, -40}, 32, {-62, -83}, 145, 0, {-46, -89}, {-46, -89}, 120, 0, 334,
     {59, -39}, 40, 86, 151, 90, 34},
    // Owl: broad, tufted, both eyes
    {{{-50, -92}, {-52, -128}, {-15, -115}, {24, -129}, {29, -93}, {43, -66}, {47, -40}, {43, -20}, {43, -5}, {33, -1},
      {27, -6}, {17, -6}, {-5, -6}, {-31, -11}, {-50, -34}, {-54, -64}},
     {{-37, -53}, {-14, -56}, {33, -34}},
     {16, -76}, {38, -12}, 30, {-18, -76}, 0, 104, {-35, -94}, {1, -94}, 230, 230, 404,
     {34, -16}, 720, 46, 196, 150, 8},
};
}
