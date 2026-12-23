#include "display.h"
#include "shapes.h"

// A bird on a branch at the right of the screen, singing into the dark. Bird
// sends it off the branch and another in, Song grows leaves along the branch, Swoop leans it and lifts its
// tail, Rasp ruffles its feathers. Its beak opens with the sound of each chirp.
namespace chirp {
struct At { opxy::i32 x, y; };  // Q10 pixels, mostly from the feet

namespace {
using namespace opxy::draw;
using opxy::i32;
using opxy::u32;

const u32 kBody = 0, kBreast = 1, kWing = 2;                 // paths, and their nodes
const u32 kUpper = 3, kLower = 4, kEye = 5, kOther = 6, kPupil = 7, kOtherPupil = 8;
const u32 kLegs = 9, kLeaves = 11, kLeafCount = 10;
const u32 kTail = 21, kFeathers = 3;   // the lowest feather first
const u32 kGape = 24, kJaw = 25, kFront = 26, kShade = 27;   // the owl's beak, from the front
const u32 kSideBeak[2] = {kUpper, kLower}, kFrontBeak[4] = {kGape, kJaw, kFront, kShade};
const u32 kBranch = 28;                                      // a side twig, then the branch
const i32 kPerch = 173;                                      // the branch's top

// The entrance when the page or track is opened, in 1024ths of a second: the
// branch rises from below the screen with the bird close behind, there by 200 ms,
// and the leaves open one after another.
const i32 kRise = 200, kRising = 171, kBirdAfter = 17;
const i32 kLeavesAfter = 80, kNextLeaf = 12, kOpening = 110;
const i32 kEntrance = kLeavesAfter + 9 * kNextLeaf + kOpening;
// How much of a move is left, slowing to a stop without a bounce.
i32 left(i32 age, i32 lasting) {
    const i32 rest = unit - clamp(age, 0, lasting) * unit / lasting;
    return rest * rest / unit * rest / unit;
}

// The jump when Bird is turned: up a little, then forwards and down off the branch
// until it is below the screen. The next bird drops in from beyond the top right,
// head first, and rights itself as it slows onto the branch.
const i32 kJump = 230;                    // each way
const i32 kUp = 138, kDown = 368;         // pixels: 13 up, and 230 below at the end
const i32 kAcross = 50;
const i32 kAbove = 200, kBeyond = 150;    // where the next one starts, from its place
const i32 kDive = 250;                    // how far they tip, tenths of a degree

struct Leaf { i32 x, y, angle; };  // the stem, and where it points, tenths of a degree
const Leaf kLeafAt[kLeafCount] = {
    {318, 181, 1300}, {240, 167, 2250}, {282, 170, 2350}, {262, 178, 1200}, {213, 162, 1950},
    {362, 184, 1150}, {288, 199, 1650}, {228, 167, 1150}, {300, 189, 700},  {438, 185, 1080}};

i32 ease(i32 value, i32 target, i32 elapsed) {
    const i32 away = target - value;
    if (away > -6 && away < 6) return target;
    const i32 step = away * clamp(elapsed * 18, 0, unit) / unit;
    return step ? value + step : target;
}

At turned(At p, At about, Turn t) {
    const i32 x = (p.x - about.x) >> 3, y = (p.y - about.y) >> 3;
    return {about.x + ((x * t.cos - y * t.sin) >> 7), about.y + ((x * t.sin + y * t.cos) >> 7)};
}
// Poses an element: its origin, its size and a turn.
void pose(Frame& frame, u32 node, At at, i32 scale, Turn t) {
    const i32 c = (scale * t.cos) >> 10, s = (scale * t.sin) >> 10;
    affine(frame, node, Matrix{c, s, -s, c, at.x, at.y});
}

// A bird's shape, in Q10.
struct Look {
    const Shape& a;
    At at(Spot Shape::*spot) const { return {(a.*spot).x * unit, (a.*spot).y * unit}; }
    At key(u32 k) const { return {a.keys[k].x * unit, a.keys[k].y * unit}; }
    i32 size(opxy::i16 Shape::*field) const { return a.*field * unit; }
};

// How far Swoop turns the tail, tenths of a degree: down when steady, up in a
// dive, but never past upright (the wren's is nearly there already).
i32 lifted(const Look& look, i32 swoop) {
    const i32 lift = swoop - unit / 2;
    const i32 raise = -lift * (lift > 0 ? 760 : 300) / unit, most = -780 - look.size(&Shape::points) / unit;
    return raise > most ? raise : most;
}

// The body: a curve through the bird's keys, its rump turned with the tail and
// its feathers standing out where they are ruffled.
void outline(const Look& look, i32 swoop, i32 rasp, At* round) {
    At keys[kKeys];
    for (u32 k = 0; k < kKeys; ++k) keys[k] = look.key(k);
    const i32 raise = lifted(look, swoop);
    const Turn tail = rotation(raise), rump = rotation(raise / 3);  // the rump follows some of the way
    const At root = look.at(&Shape::root);
    for (u32 k = 7; k <= 10; ++k) keys[k] = turned(keys[k], root, k == 7 ? rump : tail);
    // Catmull-Rom, a quarter at a time, in 128ths.
    static const i32 curve[4][4] = {{0, 128, 0, 0}, {-9, 111, 29, -3}, {-8, 72, 72, -8}, {-3, 29, 111, -9}};
    for (u32 i = 0; i < 64; ++i) {
        At sum = {0, 0};
        for (u32 n = 0; n < 4; ++n) {
            const At& key = keys[(i / 4 + n + kKeys - 1) % kKeys];
            sum.x += (key.x >> 4) * curve[i % 4][n];
            sum.y += (key.y >> 4) * curve[i % 4][n];
        }
        round[i] = {sum.x >> 3, sum.y >> 3};
    }
    // Every other point stands straight out, all round but for the face and tail.
    for (u32 i = 7; i < 60; i += 2) {
        if (i > 23 && i < 47) continue;
        const At &a = round[i - 1], &b = round[i + 1];
        const i32 x = (b.y - a.y) >> 4, y = (a.x - b.x) >> 4;
        const i32 wide = x < 0 ? -x : x, tall = y < 0 ? -y : y;
        const i32 length = wide > tall ? wide + tall * 3 / 8 : tall + wide * 3 / 8;
        const i32 out = (length < 320 ? length : 320) * rasp / 1024 * (i % 4 == 1 ? 5 : 4) / 4;  // Q6, by the feathers' own width
        round[i].x += x * out * 16 / (length + 1);
        round[i].y += y * out * 16 / (length + 1);
    }
}

template <class PathType> void lay(PathType& path, const At* points) {
    for (u32 i = 0; i < 64; ++i) path.points[i] = {points[i].x, points[i].y};
}

// The belly: the body's own edge, ruffled or not, from under the tail to the
// throat, and a curve back inside. The owl faces us, so its body shows all round:
// there the edge is drawn in by a seventh.
void belly(const Look& look, const At* round, At* front) {
    const Spot* line = look.a.belly;
    const At middle = {-10 * unit, -40 * unit};
    const auto edge = [&](u32 i) {
        const At p = round[i];
        return look.a.front ? At{p.x - (p.x - middle.x) / 7, p.y - (p.y - middle.y) / 7} : p;
    };
    // The owl's is one smooth round, so its curve sets off the way the edge was going.
    const bool round_off = look.a.front != 0;
    const u32 tail = round_off ? 41 : 40, throat = round_off ? 57 : 60;
    const u32 outer = 2 * (throat - tail), each = (64 - outer) / 4;
    for (u32 i = 0; i < outer; ++i) {
        const At p = edge(tail + i / 2), q = edge(tail + (i + 1) / 2);
        front[i] = {(p.x + q.x) / 2, (p.y + q.y) / 2};
    }
    const auto at = [&](u32 k) {
        return k == 0 ? edge(throat) : k < 4 ? At{line[k - 1].x * unit, line[k - 1].y * unit} : edge(tail);
    };
    for (u32 i = 0; i < 4 * each; ++i) {  // Catmull-Rom
        const u32 k = i / each;
        const At a = k ? at(k - 1) : edge(round_off ? throat - 4 : throat), b = at(k), c = at(k + 1);
        const At d = k < 3 ? at(k + 2) : edge(round_off ? tail + 4 : tail);
        const i32 t = static_cast<i32>(i % each) * unit / static_cast<i32>(each), tt = t * t / unit, ttt = tt * t / unit;
        const i32 wa = (2 * tt - ttt - t) / 2, wc = (4 * tt - 3 * ttt + t) / 2, wd = (ttt - tt) / 2, wb = unit - wa - wc - wd;
        front[outer + i] = {((a.x >> 4) * wa + (b.x >> 4) * wb + (c.x >> 4) * wc + (d.x >> 4) * wd) >> 6,
                         ((a.y >> 4) * wa + (b.y >> 4) * wb + (c.y >> 4) * wc + (d.y >> 4) * wd) >> 6};
    }
}

// The wing from shoulder to tip, its lower edge scalloped by three feathers,
// which Rasp spreads.
void wing(const Look& look, i32 rasp, At* round) {
    // Along and across the wing, percent.
    static const opxy::i8 shape[16][2] = {{0, 0},   {6, -30}, {22, -46}, {42, -44}, {62, -34}, {82, -18}, {100, 0},  {88, 14},
                                          {78, 14}, {72, 34}, {60, 32},  {52, 52},  {40, 48},  {26, 50},  {10, 38}, {2, 18}};
    const At from = look.at(&Shape::shoulder), to = look.at(&Shape::wingtip);
    const i32 width = look.size(&Shape::wing);
    const i32 along_x = to.x - from.x, along_y = to.y - from.y;
    // A step across is a quarter turn from along; near enough its length for wings this level.
    const i32 length = (along_x < 0 ? -along_x : along_x) + (along_y < 0 ? -along_y : along_y) / 3;
    for (u32 i = 0; i < 64; ++i) {
        const opxy::i8 *a = shape[i / 4], *b = shape[(i / 4 + 1) % 16];
        const i32 n = static_cast<i32>(i % 4);
        const i32 u = a[0] * 4 + (b[0] - a[0]) * n;
        i32 v = a[1] * 4 + (b[1] - a[1]) * n;
        if (i / 4 == 7 || i / 4 == 9 || i / 4 == 11) v += (n ? 4 - n : 4) * rasp / 40;
        const i32 across = (width / 32 * v / 400) * 32;
        round[i] = {from.x + (along_x >> 4) * u / 25 - (along_y >> 4) * (across >> 4) / (length >> 8),
                    from.y + (along_y >> 4) * u / 25 + (along_x >> 4) * (across >> 4) / (length >> 8)};
    }
}
}

inline void display_reset(DisplayState& state) { state = DisplayState{}; }

inline void display(DisplayState& state, const opxy::SynthScreenInput& input, Frame& frame) {
    const i32 bird = static_cast<i32>(static_cast<u32>(params::Values(input.slots().data()).bird()));
    const auto along = [&input](params::Id id) { return input.normalized(id).toQ31() >> 21; };
    const i32 song = along(params::Id::Song), swoop = along(params::Id::Swoop), rasp = along(params::Id::Rasp);
    // How loud the track's voices sang since the last frame, on average.
    i32 loud = 0;
    if (input.audio.words.size()) {
        const u32 heard = input.audio.words[0];
        const i32 blocks = static_cast<i32>(heard >> 16);
        if (blocks > 0 && blocks < 0x8000) loud = clamp(static_cast<i32>(heard & 0xffffu) * 26 / blocks, 0, unit);
    }
    const u32 track = input.track().firmwareIndex();
    const i32 elapsed = clamp(input.elapsed(), 0, 205);
    const bool jump = !state.drawn || state.track != track || input.reducedMotion();
    const DisplayState before = state;
    if (!state.drawn || state.track != track) state.age = 0;
    else state.age = clamp(state.age + clamp(elapsed, 0, 102), 0, kEntrance);
    if (input.reducedMotion()) state.age = kEntrance;
    state.track = track;
    if (jump) {
        state.bird = bird;
        state.jump = 0;
    } else if (state.jump || state.bird != bird) {
        const bool leaving = state.jump < kJump;
        state.jump += clamp(elapsed, 0, 102);
        if (leaving && state.jump >= kJump) state.bird = bird;  // whichever it is by now
        if (state.jump >= 2 * kJump) state.jump = 0;
    }
    state.song = jump ? song : ease(state.song, song, elapsed);
    state.swoop = jump ? swoop : ease(state.swoop, swoop, elapsed);
    state.rasp = jump ? rasp : ease(state.rasp, rasp, elapsed);
    state.mouth = loud > state.mouth || input.reducedMotion() ? loud : ease(state.mouth, loud, elapsed * 2);

    const Look look = {kShapes[state.bird]};
    if (!before.drawn || before.bird != state.bird || before.swoop != state.swoop || before.rasp != state.rasp) {
        state.key = state.key % 0x7ffffffeu + 1;
        At round[64];
        outline(look, state.swoop, state.rasp, round);
        lay(frame.paths[kBody], round);
        At front[64];
        belly(look, round, front);
        lay(frame.paths[kBreast], front);
        wing(look, state.rasp, round);
        lay(frame.paths[kWing], round);
        for (u32 p = 0; p < 3; ++p) frame.paths[p].key = state.key;
    }
    state.drawn = 1;

    // Swoop leans the bird about its feet, from upright to a dive; a loud chirp
    // a little more. Its outlines are drawn from the feet.
    const bool leaving = state.jump < kJump;
    const i32 gone = (leaving ? state.jump : 2 * kJump - state.jump) * unit / kJump;
    const i32 more = gone * gone / unit;
    const i32 tipped = -kDive * gone / unit;
    const i32 leaning = 90 - state.swoop * 290 / unit - state.mouth * 25 / unit + tipped;
    const Turn lean = rotation(leaning);
    const At feet = {look.size(&Shape::perch) + (leaving ? -kAcross * gone : kBeyond * more),
                     kPerch * unit + kRise * left(state.age - kBirdAfter, kRising) +
                         (leaving ? kDown * more - kUp * gone : -kAbove / 2 * (gone + more))};
    const auto stand = [&](u32 node, At p, i32 scale, Turn t) {  // at a point from the feet
        pose(frame, node, turned({feet.x + p.x, feet.y + p.y}, feet, lean), scale, t);
    };
    for (u32 p = 0; p < 3; ++p) stand(p, {0, 0}, unit, lean);
    // The tail's feathers fan out from under the rump, wider in a dive or when ruffled.
    const i32 dive = state.swoop > unit / 2 ? state.swoop - unit / 2 : 0;
    const i32 fan = look.size(&Shape::fan) / 64 * (unit + dive + state.rasp * 3 / 4) / unit * 64;
    const i32 pointing = look.size(&Shape::points) / unit + lifted(look, state.swoop) + leaning;
    const i32 length = look.size(&Shape::length) / 60, taper = look.size(&Shape::taper) / 100;
    const i32 broad = look.size(&Shape::feather) / 100, apart = broad * 5 / 2;  // roots side by side
    const Turn middle = rotation(pointing);
    const At root = turned({feet.x + look.at(&Shape::root).x, feet.y + look.at(&Shape::root).y}, feet, lean);
    for (i32 i = 0; i < static_cast<i32>(kFeathers); ++i) {
        const i32 out = 1 - i;  // from the middle feather, downwards
        const i32 along = length * (unit - taper * out * out) / unit;
        const Turn t = rotation(pointing + fan * out / 2 / unit);
        affine(frame, kTail + static_cast<u32>(i),
               Matrix{(along * t.cos) >> 10, (along * t.sin) >> 10, -((broad * t.sin) >> 10), (broad * t.cos) >> 10,
                      root.x - ((out * apart * middle.sin) >> 10), root.y + ((out * apart * middle.cos) >> 10)});
    }
    const At beak = look.at(&Shape::beak);
    const i32 bill = look.size(&Shape::bill) / 100, front = look.size(&Shape::front) / 100;
    if (bill < 64) {
        for (u32 node : kSideBeak) conceal(frame, node);
    } else {
        const Turn upper = rotation(leaning + state.mouth * 260 / unit);
        stand(kUpper, beak, bill, upper);
        stand(kLower, beak, bill, rotation(leaning - state.mouth * 340 / unit));
    }
    if (front < 64) {
        for (u32 node : kFrontBeak) conceal(frame, node);
    } else {
        // The lower half hides behind the upper, and drops to open on the dark.
        const i32 drop = state.mouth * 11 - 3 * unit;
        const At upper = {beak.x, beak.y - state.mouth * 3 / 2}, jaw = {beak.x, beak.y + (drop * (front >> 2) >> 8)};
        stand(kFront, upper, front, lean);
        stand(kShade, upper, front, lean);
        stand(kJaw, jaw, front, lean);
        const At gape = turned({feet.x + beak.x, feet.y + beak.y}, feet, lean);
        const i32 tall = (front >> 2) * clamp(drop + 3 * unit / 2, 3 * unit, 12 * unit) / (10 * 256);
        affine(frame, kGape, Matrix{(front * lean.cos) >> 10, (front * lean.sin) >> 10, -((tall * lean.sin) >> 10), (tall * lean.cos) >> 10, gape.x, gape.y});
    }
    const auto eye = [&](u32 ring, u32 pupil, At at, i32 size) {
        if (size < 64) {
            conceal(frame, ring);
            conceal(frame, pupil);
            return;
        }
        // The owl's eyes are ringed; the others' rings are only a glint wide.
        stand(ring, at, size, lean);
        stand(pupil, at, size > 1300 ? size * 6 / 10 : size * 8 / 10, lean);
    };
    eye(kEye, kPupil, look.at(&Shape::eye), look.size(&Shape::eye_size) / 100);
    eye(kOther, kOtherPupil, look.at(&Shape::other), look.size(&Shape::other_size) / 100);
    for (u32 leg = 0; leg < 2; ++leg)
        pose(frame, kLegs + leg, {feet.x + (leg ? 9 : -5) * unit, feet.y}, unit, rotation(tipped));

    const i32 below = kRise * left(state.age, kRising);
    for (u32 i = 0; i < 2; ++i) pose(frame, kBranch + i, {0, below}, unit, {unit, 0});
    // Leaves come out one after another, each half a step ahead of its turn but the
    // first, which starts from nothing: Song 0 leaves the branch bare.
    for (u32 i = 0; i < kLeafCount; ++i) {
        const i32 shut = left(state.age - kLeavesAfter - static_cast<i32>(i) * kNextLeaf, kOpening);
        const i32 turn = i ? state.song * 10 + unit / 2 - static_cast<i32>(i) * unit : state.song * 20;
        const i32 grown = clamp(turn, 0, unit) * (unit - shut) / unit;
        if (grown < 80) {
            conceal(frame, kLeaves + i);
            continue;
        }
        pose(frame, kLeaves + i, {kLeafAt[i].x * unit, kLeafAt[i].y * unit + below}, grown, rotation(kLeafAt[i].angle));
    }
}
}
