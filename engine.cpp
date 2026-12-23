#include "core.h"
#include "songs.h"
#include <opxy/dsp/Noise.hpp>
#include <opxy/math/Exp.hpp>
#include <opxy/math/Oscillator.hpp>
#include <opxy/math/Q15.hpp>
#include <opxy/math/Q31.hpp>
#include <opxy/ui/AudioSnapshot.hpp>
#include <opxy_generated/chirp/parameters.hpp>

// A bird's voice organ has two sources, each close to a pure whistle whose
// pitch and loudness follow the muscles. Here a chirp is a drawn gesture of
// both (songs.h), stepped every 16 samples and rounded off, sung by two sines.
// Harmonics are exact polynomials of the sine, faded out before they could
// alias. Bird picks the gestures, Song how many and how fast, Swoop how far
// their pitch travels, Rasp what is added to the whistle.
namespace chirp {
namespace {
using opxy::i32;
using opxy::u32;

const u32 kTick = 16, kTicks = opxy::block_frames / kTick;
const u32 kTickHz = 2756;               // 44100 / 16
const i32 kOne = 32767;                 // Q15
const u32 kHighestKey = 681000000u;     // 7 kHz: higher keys drop by octaves
const u32 kHighest = 1071000000u;       // 11 kHz: where a gesture's pitch stops
const u32 kTwelfthEnds = 644000000u, kOctaveEnds = 966000000u;  // 6.6 and 9.9 kHz
const i32 kSettle = 3;                  // Rasp settles within a few ms, unheard

// One cycle of a sine and its first value again, Q15. Reading it is much of a
// block's cost, one cache line in every few samples, so it holds nothing else.
struct Wave {
    opxy::i16 values[513];
};
constexpr double sine_of(double x) {  // -pi..pi
    double term = x, sum = x;
    for (int n = 1; n < 14; ++n) {
        term *= -x * x / ((2 * n) * (2 * n + 1));
        sum += term;
    }
    return sum;
}
constexpr i32 sine_entry(unsigned i) {
    const double turn = static_cast<double>(i & 511u) / 512;
    const double value = 32767 * sine_of((turn < 0.5 ? turn : turn - 1) * 6.283185307179586);
    return static_cast<i32>(value < 0 ? value - 0.5 : value + 0.5);
}
constexpr Wave make_wave() {
    Wave wave{};
    for (unsigned i = 0; i <= 512; ++i) wave.values[i] = static_cast<opxy::i16>(sine_entry(i));
    return wave;
}
constexpr Wave kWave = make_wave();

// value / D as C divides, exactly: the compiler calls a slow division for it.
template <i32 D> inline i32 over(i32 value) {
    constexpr u32 shift = [] {  // the most that keeps the factor below 2^31
        u32 n = 0;
        while ((1ull << (32 + n)) / D < 0x7fffffffull) ++n;
        return n;
    }();
    constexpr i32 factor = static_cast<i32>((1ull << (31 + shift)) / D + 1);
    static_assert(D > 2 && static_cast<unsigned long long>(factor) * D - (1ull << (31 + shift)) <= 1ull << shift, "not exact");
    return (opxy::q31::multiply(value, factor) >> shift) + static_cast<i32>(static_cast<u32>(value) >> 31);
}

inline i32 q15(i32 control) { return control < 0 ? 0 : control >> 16; }
inline i32 limit(i32 value, i32 low, i32 high) { return value < low ? low : value > high ? high : value; }

// Bipolar noise, -32768..32767, from the voice's own sequence.
inline i32 chance(Voice& voice) {
    opxy::dsp::XorShift32 generator{voice.seed};
    const i32 value = generator.nextQ15();
    voice.seed = generator.state;
    return value;
}

// increment * 2^(exponent / 65536), stopping at kHighest.
inline u32 transpose(u32 increment, i32 exponent) {
    const i32 whole = exponent >> 16;
    const i32 ratio = static_cast<i32>(opxy::math::exp2Q16(exponent & 0xffff) << 14);  // Q30, 1..2
    const u32 half = static_cast<u32>(opxy::q31::multiply(static_cast<i32>(increment), ratio));
    if (whole < -1) return half >> (-1 - whole > 31 ? 31 : -1 - whole);
    u32 result = half;
    for (i32 i = -1; i < whole; ++i) {
        if (result > kHighest / 2) return kHighest;
        result <<= 1;
    }
    return result < kHighest ? result : kHighest;
}

// What the controls ask for, worked out once a block.
struct Plan {
    const Bird* bird;
    u32 first, end;        // the part of the phrase sung
    i32 pace, gaps;        // lengths and silences against the bird's own, Q12
    u32 breather;          // ticks between phrases
    i32 depth;             // Swoop, Q8: 256 is natural
    i32 rough, breath;     // Q15
    Mix mix;
};

Plan plan(const params::Values& controls) {
    Plan p;
    p.bird = &kBirds[static_cast<u32>(controls.bird())];
    // Song: 1 to 10 chirps up to 0.7; then the opening drops away and the
    // trill is left.
    const i32 song = q15(controls.song().toQ31());
    if (song < 22938) {
        p.first = 0;
        p.end = 1 + static_cast<u32>(over<22938>(song * 10));
        if (p.end > 10) p.end = 10;
    } else {
        const i32 rest = song - 22938;
        p.first = static_cast<u32>(over<9829>(rest * 8));
        p.end = 10 + static_cast<u32>(over<9829>(rest * 6));
    }
    p.pace = 4915 - (song * 2660 >> 15);   // 1.2 to 0.55
    p.gaps = 5325 - (song * 4096 >> 15);   // 1.3 to 0.3
    p.breather = static_cast<u32>(3030 - (song * 2800 >> 15));  // 1.1 s to 0.08 s
    // Swoop: still, natural at the middle, then up to 2.4 times as far.
    const i32 swoop = q15(controls.swoop().toQ31());
    p.depth = swoop <= 16384 ? swoop >> 6 : 256 + ((swoop - 16384) * 358 >> 14);
    // Rasp: harmonics and the second source from the start of its travel,
    // buzz and breath from the middle.
    const i32 rasp = q15(controls.rasp().toQ31());
    const i32 harsh = rasp > 13107 ? over<3>((rasp - 13107) * 5) : 0;
    p.rough = harsh * 11 >> 4;
    p.breath = p.bird->breath * 8 + (harsh >> 2);
    const i32 octave = p.bird->octave + (rasp * 2300 >> 15);
    const i32 twelfth = p.bird->twelfth + (rasp * 1900 >> 15);
    const i32 second = p.bird->second + ((rasp * 2700 >> 15) * (4096 - p.bird->second) >> 12);
    // A lone whistle carries further than a crowded call of the same height, so
    // it keeps 4 dB in hand.
    const u32 height = 20500u + static_cast<u32>(rasp * 11500 >> 15);
    const u32 share = (height << 12) / static_cast<u32>(4096 + octave + twelfth + second);
    p.mix.whistle = static_cast<i32>(share);
    p.mix.octave = static_cast<i32>(share * static_cast<u32>(octave) >> 12);
    p.mix.twelfth = static_cast<i32>(share * static_cast<u32>(twelfth) >> 12);
    p.mix.second = static_cast<i32>(share * static_cast<u32>(second) >> 12);
    return p;
}

// Milliseconds at a Q12 scale, in ticks, at least 1.
inline u32 ticks(u32 milliseconds, i32 scale) {
    const u32 result = (milliseconds * static_cast<u32>(scale) >> 6) * kTickHz / 64000;
    return result ? result : 1;
}

// The gesture being sung, which a turn of Bird leaves to finish.
inline const Gesture& sung(const Voice& voice) { return kBirds[voice.bird].gestures[voice.gesture]; }

inline void pass_corner(Voice& voice) {
    const Corner* const c = sung(voice).corners + voice.corner;
    voice.reciprocal = 65536u / static_cast<u32>(c[1].at - c[0].at);
}

void begin_chirp(Voice& voice, const Plan& p) {
    if (voice.index < p.first || voice.index >= p.end) voice.index = p.first;
    voice.bird = static_cast<u32>(p.bird - kBirds);
    voice.gesture = p.bird->phrase[voice.index];
    // Some birds never sing a phrase the same way twice; the first chirp and
    // the trill stay.
    const u32 whim = static_cast<u32>(chance(voice) + 32768);
    if (voice.index && voice.gesture < 3 && (whim >> 8) < p.bird->fancy) voice.gesture = (voice.gesture + 1 + (whim & 1u)) % 3;
    const Gesture& gesture = sung(voice);
    // No two chirps alike: length by 8%, level by 12%, pitch by a quarter tone.
    const i32 scale = p.pace + over<25>((p.pace * (chance(voice) >> 5) >> 10) * 2);
    const u32 length = ticks(gesture.length, scale);
    voice.step = (255u << 16) / length;
    voice.inertia = length < 120 ? 1 : length < 300 ? 2 : length < 800 ? 3 : 4;
    voice.position = 0;
    voice.corner = 0;
    pass_corner(voice);
    voice.loudness = over<100>((kOne - ((chance(voice) + 32768) >> 4)) * p.bird->level);
    voice.offset = p.bird->drift * static_cast<i32>(voice.index & 7u) * 16 + (chance(voice) >> 10) * 2;
    voice.flutter = 0;
    voice.flutter_step = gesture.flutter * (0xffffffffu / kTickHz);
    voice.pitch[0] = voice.pitch[1] = over<6>((gesture.corners[0].pitch * 16 + voice.offset) * p.depth);
    voice.singing = 1;
    ++voice.begun;
}

// One tick of the song: the pitch (Q16 octaves from the key) and level (Q15)
// the muscles head for.
void advance(Voice& voice, const Plan& p) {
    i32 level = 0;
    if (!voice.singing) {
        if (voice.rest)
            --voice.rest;
        else if (!voice.released || !voice.begun)
            begin_chirp(voice, p);
    }
    if (voice.singing) {
        const Gesture& gesture = sung(voice);
        const Corner* const corners = gesture.corners;
        const Corner& from = corners[voice.corner];
        const Corner& to = corners[voice.corner + 1];
        const i32 part = static_cast<i32>(((voice.position - (static_cast<u32>(from.at) << 16)) >> 10) * voice.reciprocal >> 7);  // Q15
        level = over<100>(from.level * 32768 + (to.level - from.level) * part);
        i32 pitch = from.pitch * 16 + ((to.pitch - from.pitch) * part >> 11) + voice.offset;
        if (gesture.flutter)
            pitch += gesture.flutter_depth * opxy::math::sinParabolicQ15(voice.flutter) >> 11;
        voice.flutter += voice.flutter_step;
        // Eighths of a semitone Q4 to Q16 octaves is 65536 / 1536; Swoop is Q8.
        pitch = over<6>(pitch * p.depth);
        voice.pitch[0] += (pitch - voice.pitch[0]) >> voice.inertia;
        level = (level >> 1) * (voice.loudness >> 1) >> 13;
        voice.position += voice.step;
        while (voice.singing && voice.position >= static_cast<u32>(corners[voice.corner + 1].at) << 16) {
            if (corners[voice.corner + 1].at == 255) {
                voice.singing = 0;
                voice.rest = ticks(gesture.gap, p.gaps);
                if (++voice.index >= p.end) {
                    voice.index = p.first;
                    voice.rest += p.breather + ((chance(voice) >> 8) * static_cast<i32>(p.breather) >> 9);
                }
            } else {
                ++voice.corner;
                pass_corner(voice);
            }
        }
    }
    voice.pitch[1] += (voice.pitch[0] - voice.pitch[1]) >> voice.inertia;
    voice.level[0] += (level - voice.level[0]) >> voice.inertia;
    voice.level[1] += (voice.level[0] - voice.level[1]) >> voice.inertia;
}

// Sixteen samples of both sources, with pitch and level gliding to where the
// tick left them.
struct Sixteen {
    i32 amplitude, swell;  // Q31
    i32 fundamental, octave, product, second;
};
// One source's sine. It and sing are apart so that each loop fits the registers.
__attribute__((noinline)) void whistle(opxy::i16* wave, u32 phase, u32 increment, i32 glide) {
    for (u32 i = 0; i < kTick; ++i) {
        const opxy::i16* const at = kWave.values + (phase >> 23);
        const i32 value = at[0];
        wave[i] = static_cast<opxy::i16>(value + opxy::q15::multiply(static_cast<opxy::i16>(at[1] - value), static_cast<opxy::i16>(phase << 9 >> 17)));
        phase += increment;
        increment += static_cast<u32>(glide);
    }
}
// Where sixteen steps of that leave the phase.
inline u32 after(u32 phase, u32 increment, i32 glide) { return phase + increment * 16 + static_cast<u32>(glide) * 120; }
__attribute__((noinline)) void sing(const Sixteen& s, const opxy::i16* first, const opxy::i16* second, i32* output) {
    const i32 fundamental = s.fundamental, octaves = s.octave, products = s.product, seconds = s.second, swell = s.swell;
    i32 amplitude = s.amplitude;
    for (u32 i = 0; i < kTick; ++i) {
        const i32 whistle = first[i];
        // cos 2x = 1 - 2 sin^2 x, and sin 3x = sin x + 2 sin x cos 2x.
        const i32 octave = kOne - (opxy::q15::product(whistle, whistle) >> 14);
        const i32 product = opxy::q15::multiply(static_cast<opxy::i16>(whistle), static_cast<opxy::i16>(octave));
        const i32 sum = (opxy::q15::product(whistle, fundamental) + opxy::q15::product(octave, octaves) +
                         opxy::q15::product(product, products) + opxy::q15::product(second[i], seconds)) >> 15;
        output[i] = opxy::q15::product(sum, opxy::q15::top(amplitude));
        amplitude += swell;
    }
}

// What is left of a harmonic, Q12, as it fades out over the 1.4 kHz of whistle
// below the pitch where it would reach 19.8 kHz.
inline i32 below(u32 increment, u32 highest) {
    return increment >= highest ? 0 : limit(static_cast<i32>((highest - increment) >> 15), 0, 4096);
}

inline void settle(i32& value, i32 target) {
    const i32 move = (target - value) >> kSettle;
    value = move ? value + move : target;
}
}

// Callbacks run serially per voice; owner is a stable nonzero voice ID.
inline void initialize(Voice& voice, Shared& shared, u32 owner) {
    voice = Voice{};
    voice.seed = (owner * 2654435761u + shared.notes * 40503u) | 1u;
    voice.fresh = 1;
}
// The sound in flight, if any, glides into the new note's.
inline void start(Voice& voice, Shared& shared, u32 owner) {
    voice.seed = (voice.seed ^ (++shared.notes * 2654435761u + owner * 7919u)) | 1u;
    voice.fresh = 1;
    voice.begun = voice.released = voice.singing = voice.rest = voice.index = 0;
}
// The chirp in the air is finished; no other begins.
inline void release(Voice& voice, Shared&, u32) { voice.released = 1; }
inline void destroy(Voice&, Shared&, u32) {}

inline void render(Voice& voice, Shared&, u32, opxy::Output output, opxy::Parameters parameters, opxy::Pitch pitch,
                   const opxy::AudioContext& audio) {
    if (voice.released && voice.begun && !voice.singing && voice.amplitude < 1 << 20) {
        for (u32 i = 0; i < opxy::block_frames; ++i) output[i] = 0;
        return;
    }
    const params::Values controls{parameters};
    const Plan p = plan(controls);
    if (voice.fresh) {
        voice.fresh = 0;
        if (!voice.amplitude) voice.mix = p.mix;
    }
    i32 loudest = 0;
    for (u32 tick = 0; tick < kTicks; ++tick) {
        advance(voice, p);
        // The key, up by the bird's octaves while that stays below 7 kHz.
        u32 key = pitch[tick * kTick];
        while (key > kHighestKey) key >>= 1;
        for (u32 octave = 0; octave < p.bird->octaves && key <= kHighestKey / 2; ++octave) key <<= 1;
        // Breath: noise as wide as a tick, on level and pitch alike.
        const i32 air = chance(voice);
        i32 level = voice.level[1];
        i32 bend = 0;
        if (p.rough) {
            voice.rough += p.bird->rough * (0xffffffffu / kTickHz);
            const i32 beat = opxy::math::sinParabolicQ15(voice.rough);
            level -= (level * ((32768 + beat) >> 1) >> 15) * (p.rough >> 3) >> 12;
            bend = (beat >> 4) * (p.rough >> 5) >> 8;
        }
        level -= (level * ((air + 32768) >> 1) >> 15) * p.breath >> 15;
        bend += (air >> 4) * (p.breath >> 5) >> 9;
        level = limit(level, 0, kOne);
        if (level > loudest) loudest = level;
        const u32 target = transpose(key, voice.pitch[1] + bend);
        const u32 second = transpose(key, voice.pitch[1] - bend + p.bird->apart);
        // From silence the pitch starts in place instead of gliding there.
        if (!voice.amplitude) {
            voice.increment = target;
            voice.second_increment = second;
        }
        settle(voice.mix.whistle, p.mix.whistle);
        settle(voice.mix.octave, p.mix.octave);
        settle(voice.mix.twelfth, p.mix.twelfth);
        settle(voice.mix.second, p.mix.second);
        Sixteen s;
        opxy::i16 waves[2][kTick];
        const i32 glide = static_cast<i32>(target - voice.increment) >> 4;
        const i32 second_glide = static_cast<i32>(second - voice.second_increment) >> 4;
        whistle(waves[0], voice.phase, voice.increment, glide);
        whistle(waves[1], voice.second_phase, voice.second_increment, second_glide);
        voice.phase = after(voice.phase, voice.increment, glide);
        voice.second_phase = after(voice.second_phase, voice.second_increment, second_glide);
        s.amplitude = voice.amplitude;
        s.swell = ((level << 16) - voice.amplitude) >> 4;
        const u32 highest = target > voice.increment ? target : voice.increment;
        const i32 twelfth = voice.mix.twelfth * below(highest, kTwelfthEnds) >> 12;
        s.fundamental = voice.mix.whistle + twelfth;
        s.octave = voice.mix.octave * below(highest, kOctaveEnds) >> 12;
        s.product = twelfth * 2;
        s.second = voice.mix.second;
        sing(s, waves[0], waves[1], output + tick * kTick);
        voice.increment = target;
        voice.second_increment = second;
        voice.amplitude = level << 16;
    }
    // For the beak: how loud this voice sings, 0 to 100, and that it was heard.
    audio.add_packed16(0, static_cast<u32>(loudest * 100 >> 15) | 1u << 16);
}
}
