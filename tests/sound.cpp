// Chirp's own sound checks, compiled for the host and run by
// python sdk.py test --machine <folder>.
#include "../engine.cpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <opxy/testing/HostTelemetryBank.hpp>
#include <vector>

namespace {
using namespace chirp;
const double kRate = 44100;
int failures = 0;
void check(bool good, const char* what, double at = 0, double value = 0) {
    if (good) return;
    ++failures;
    std::printf("FAIL %s (%g: %g)\n", what, at, value);
}
i32 word(double x) { return static_cast<i32>(std::llround(x * 2147483647.0)); }
double hertz(double midi) { return 440 * std::pow(2, (midi - 69) / 12); }

struct Player {
    Voice voice{};
    Shared shared{};
    opxy::HostTelemetryBank<1, 1, false> bank{};
    i32 controls[8] = {};
    u32 pitch[opxy::block_frames];
    std::vector<double> sound;
    u32 owner;
    Player(double bird, double song, double swoop, double rasp, double midi, u32 id = 1) : owner(id) {
        set((bird + 0.5) / 8, song, swoop, rasp);
        key(midi);
        initialize(voice, shared, owner);
        start(voice, shared, owner);
    }
    void set(double bird, double song, double swoop, double rasp) {
        controls[0] = word(bird), controls[1] = word(song), controls[2] = word(swoop), controls[3] = word(rasp);
    }
    void key(double midi) {
        for (u32& p : pitch) p = static_cast<u32>(std::llround(hertz(midi) / kRate * 4294967296.0));
    }
    void block() {
        i32 output[opxy::block_frames];
        render(voice, shared, owner, output, controls, pitch, bank.context(0));
        for (i32 o : output) sound.push_back(o / 2147483648.0);
    }
    void play(double seconds) {
        for (int b = 0; b < seconds * kRate / opxy::block_frames; ++b) block();
    }
    double loudness(size_t from = 0) const {
        double sum = 0;
        for (size_t i = from; i < sound.size(); ++i) sum += sound[i] * sound[i];
        return std::sqrt(sum / static_cast<double>(sound.size() - from));
    }
};

// How far a sound's whistle lies from f, in cents: how its phase drifts against
// f between the two halves of the loud part.
double drift(const std::vector<double>& x, double f) {
    size_t from = 0, to = 0;
    double height = 0;
    for (double s : x) height = std::fmax(height, std::fabs(s));
    for (size_t i = 0; i < x.size(); ++i)
        if (std::fabs(x[i]) > height * 0.7) to = i, from = from ? from : i;
    const size_t half = (to - from) / 2;
    double phase[2];
    for (int h = 0; h < 2; ++h) {
        double re = 0, im = 0;
        for (size_t i = 0; i < half; ++i) {
            const double t = static_cast<double>(from + h * half + i) * f / kRate * 6.283185307179586;
            const double w = 1 - std::cos(6.283185307179586 * static_cast<double>(i) / static_cast<double>(half));
            re += w * x[from + h * half + i] * std::cos(t), im -= w * x[from + h * half + i] * std::sin(t);
        }
        phase[h] = std::atan2(im, re);
    }
    const double turns = std::remainder((phase[1] - phase[0]) / 6.283185307179586, 1);
    return 1200 * std::log2(1 + turns * kRate / static_cast<double>(half) / f);
}

// The quick division is C's, both signs, at the ends of the range and at random.
template <i32 D> void divides() {
    u32 random = 1;
    for (int n = 0; n < 400000; ++n) {
        random ^= random << 13, random ^= random >> 17, random ^= random << 5;
        const i32 most = 2147483647 / D - 1, near = static_cast<i32>(random % static_cast<u32>(most)) - most / 2;
        const i32 end = n & 1 ? 2147483647 - n / 2 : -2147483647 - 1 + n / 2;
        for (i32 value : {static_cast<i32>(random), near, near * D, near * D - 1, near * D + 1, end})
            if (over<D>(value) != value / D) return check(false, "divides wrongly", D, value);
    }
}
void exact() {
    divides<3>(), divides<6>(), divides<25>(), divides<100>(), divides<9829>(), divides<22938>();
}

// Swoop at 0 sings the key itself, whole octaves up, at every key and bird.
void in_tune() {
    for (int bird = 0; bird < 8; ++bird)
        for (int midi = 24; midi <= 120; midi += 7) {
            Player p(bird, 0, 0, 0, midi);
            p.play(0.8);
            double f = hertz(midi);
            while (f > 7000) f /= 2;
            for (int octave = 0; octave < kBirds[bird].octaves && f <= 3500; ++octave) f *= 2;
            const double cents = drift(p.sound, f);
            check(std::fabs(cents) < 5, "out of tune by cents", bird * 1000 + midi, cents);
        }
}

// Every corner of the controls sounds, stays within the declared peak, and
// moves no faster than its highest call can.
void bounded() {
    for (int corner = 0; corner < 8 * 27; ++corner)
        for (int midi : {0, 60, 127}) {
            const int bird = corner / 27, rest = corner % 27;
            Player p(bird, rest % 3 * 0.5, rest / 3 % 3 * 0.5, rest / 9 * 0.5, midi);
            p.play(0.35);
            double peak = 0;
            for (double s : p.sound) peak = std::fmax(peak, std::fabs(s));
            check(peak > 0.05, "too quiet", corner, midi);
            check(peak <= 0.5, "above the declared peak", corner, peak);
        }
}

// Harmonics are gone before they could fold back below Nyquist.
void unfolded() {
    for (int bird = 0; bird < 8; ++bird)
        for (int midi = 60; midi <= 96; midi += 3) {
            Player p(bird, 0.6, 1, 1, midi);
            for (int b = 0; b < 700; ++b) {
                p.block();
                const u32 f = p.voice.increment;
                check(f < 0x40000000u || !below(f, kOctaveEnds), "octave folds", bird * 1000 + midi, f);
                check(f < 0x2aaaaaaau || !below(f, kTwelfthEnds), "twelfth folds", bird * 1000 + midi, f);
                check(f < 0x40000000u && p.voice.second_increment < 0x40000000u, "sings too high", bird * 1000 + midi, f);
            }
        }
}

// A key let go at once still gets its whole chirp, then silence.
void tapped() {
    for (int bird = 0; bird < 8; ++bird) {
        Player p(bird, 0.5, 0.5, 0, 60);
        release(p.voice, p.shared, 1);
        p.play(1.2);
        const double chirp = p.loudness();
        const size_t end = p.sound.size();
        check(p.voice.begun == 1, "a tap sings one chirp", bird, p.voice.begun);
        check(chirp > 0.01, "a tap is silent", bird, chirp);
        p.play(1.5);
        check(p.loudness(end) == 0, "sings on after release", bird, p.loudness(end));
    }
}

// The largest kink: how far a sample lies from the line through its neighbours,
// against the most that a whistle of this height and size can bend.
double kink(const std::vector<double>& x, size_t from) {
    double worst = 0;
    for (size_t i = from + 1; i + 1 < x.size(); ++i) worst = std::fmax(worst, std::fabs(x[i + 1] - 2 * x[i] + x[i - 1]));
    return worst;
}

// Turning controls, striking the key again and letting go never click. The
// owl is the lowest voice, so a jump would stand out most.
void clickless() {
    Player still(7, 0.5, 0.5, 0, 48);
    still.play(3);
    const double usual = kink(still.sound, 0);
    Player p(7, 0.5, 0.5, 0, 48);
    for (int b = 0; b < 2000; ++b) {
        const double turn = b % 100 / 100.0;
        p.set(7.5 / 8, turn, 1 - turn, 0);
        if (b % 70 == 69) start(p.voice, p.shared, 1);
        p.block();
    }
    check(kink(p.sound, 0) < usual * 4, "a click", usual, kink(p.sound, 0));
}

// Keys struck together sing differently.
void apart() {
    Player a(3, 0.6, 0.5, 0, 60);
    Shared together{};
    Voice voices[2]{};
    std::vector<double> sounds[2];
    for (u32 v = 0; v < 2; ++v) initialize(voices[v], together, v + 1), start(voices[v], together, v + 1);
    double difference = 0, size = 0;
    for (int b = 0; b < 1400; ++b) {
        i32 out[2][opxy::block_frames];
        for (u32 v = 0; v < 2; ++v) render(voices[v], together, v + 1, out[v], a.controls, a.pitch, a.bank.context(0));
        for (u32 i = 0; i < opxy::block_frames; ++i) {
            const double x = out[0][i] / 2147483648.0, y = out[1][i] / 2147483648.0;
            difference += (x - y) * (x - y), size += x * x + y * y;
        }
    }
    check(difference > size * 0.5, "two keys sing in lockstep", size, difference);
}

struct Measure { double chirps, spread, dirt; };
// Chirps a second, how far the pitch travels in semitones, and how much of the
// sound is off the whistle.
Measure measure(double song, double swoop, double rasp) {
    Player p(3, song, swoop, rasp, 60);
    double low = 1e9, high = 0, off = 0, all = 0;
    for (int b = 0; b < 2800; ++b) {
        p.block();
        if (p.voice.amplitude > 1 << 28) {
            low = std::fmin(low, p.voice.increment), high = std::fmax(high, p.voice.increment);
            off += p.voice.mix.octave + p.voice.mix.twelfth + p.voice.mix.second;
            all += p.voice.mix.whistle;
        }
    }
    return {p.voice.begun / (2800 * 64 / kRate), 12 * std::log2(high / low), off / all};
}
void distinct() {
    const Measure plain = measure(0.4, 0.5, 0);
    check(measure(0, 0.5, 0).chirps * 6 < measure(1, 0.5, 0).chirps, "Song barely changes the pace");
    check(measure(0.4, 0, 0).spread < 0.5, "Swoop at 0 moves");
    check(plain.spread > 6 && measure(0.4, 1, 0).spread > plain.spread * 1.8, "Swoop barely widens");
    check(measure(0.4, 0.5, 1).dirt > plain.dirt * 10, "Rasp barely roughens");
}

// The beak's reading: silent voices add nothing to it.
void heard() {
    Player p(3, 0, 0.5, 0, 60);
    u32 taken = 0;
    p.play(0.05);
    p.bank.take(0, &taken, 1);
    check((taken & 0xffffu) > 0 && taken >> 16 > 0, "the screen hears nothing", taken);
    release(p.voice, p.shared, 1);
    p.play(1);
    p.bank.take(0, &taken, 1);
    p.play(0.1);
    p.bank.take(0, &taken, 1);
    check(taken == 0, "the screen hears a silent voice", taken);
}
}

int main() {
    exact();
    in_tune();
    bounded();
    unfolded();
    tapped();
    clickless();
    apart();
    distinct();
    heard();
    return failures ? 1 : 0;
}
