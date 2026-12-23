// Chirp's screen checks: python sdk.py test --machine <folder>.
#include "screen.hpp"
#include <cstdio>
#include <cstring>
#include <initializer_list>

namespace {
int failures = 0;
void check(bool good, const char* what, double at = 0, double value = 0) {
    if (good) return;
    if (++failures < 20) std::printf("FAIL %s (%g: %g)\n", what, at, value);
}
double q10(opxy::i32 v) { return v / 1024.0; }

// The device's rules for outlines, and the bird's place at the right.
void drawable(const Screen& s, double at) {
    check(opxy::draw::valid(s.frame), "invalid frame", at);
    for (int p = 0; p < 3; ++p) {
        const auto& path = s.frame.paths[p];
        const auto& node = s.frame.nodes[p];
        for (int i = 0; i < 64; ++i) {
            const auto &a = path.points[(i + 63) % 64], &b = path.points[i], &c = path.points[(i + 1) % 64];
            const double ux = q10(b.x - a.x), uy = q10(b.y - a.y), vx = q10(c.x - b.x), vy = q10(c.y - b.y);
            check(std::hypot(vx, vy) > (i == 63 ? 0.25 : 0.126), "points merge", at + p, i);
            const double turn = std::fabs(std::atan2(ux * vy - uy * vx, ux * vx + uy * vy)) * 57.29578;
            check(turn < 177, "outline turns back on itself", at + p, i);
            const double x = q10(node.x) + q10(b.x) * q10(node.a) + q10(b.y) * q10(node.c);
            const double y = q10(node.y) + q10(b.x) * q10(node.b) + q10(b.y) * q10(node.d);
            check(x > 240 && x < 484, "the bird leaves the right of the screen", at + p, x);
            check(y > 24 && y < 216, "the bird meets the header or the edge", at + p, y);
        }
    }
    for (int n = 3; n < 28; ++n)
        check(s.frame.nodes[n].paint == opxy::draw::Paint::hidden || s.frame.nodes[n].x > 200 * 1024, "something is drawn at the left", at + n, q10(s.frame.nodes[n].x));
    for (int n = 21; n < 24; ++n) {  // each tail feather's end
        const auto& node = s.frame.nodes[n];
        for (int side : {-5, 5}) {
            const double x = q10(node.x) + 58 * q10(node.a) + side * q10(node.c), y = q10(node.y) + 58 * q10(node.b) + side * q10(node.d);
            check(x > 240 && x < 479 && y > 24 && y < 216, "the tail leaves the screen", at + n, x < 479 && x > 240 ? y : x);
        }
    }
}

// How far a point is from an outline, in pixels: below 0 inside it.
double outside(const opxy::draw::Point* round, double x, double y) {
    double nearest = 1e9;
    bool inside = false;
    for (int i = 0; i < 64; ++i) {
        const double ax = q10(round[i].x), ay = q10(round[i].y), bx = q10(round[(i + 1) % 64].x), by = q10(round[(i + 1) % 64].y);
        const double dx = bx - ax, dy = by - ay;
        double t = ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy);
        t = t < 0 ? 0 : t > 1 ? 1 : t;
        nearest = std::fmin(nearest, std::hypot(x - ax - t * dx, y - ay - t * dy));
        if ((ay > y) != (by > y) && x < ax + (y - ay) * dx / dy) inside = !inside;
    }
    return inside ? -nearest : nearest;
}
// The belly keeps to the body. Seen from the side it is the body's own edge from
// the throat to under the tail; the owl's, from the front, has the body all round it.
void fits(const Screen& s, int bird, double at) {
    const auto *body = s.frame.paths[0].points, *belly = s.frame.paths[1].points;
    for (int i = 0; i < 64; ++i) {
        const double out = outside(body, q10(belly[i].x), q10(belly[i].y));
        check(out < (bird == 7 ? -2 : 0.1), "the belly leaves the body", at, out);
    }
    if (bird == 7) return;
    for (int i = 41; i < 60; ++i) {
        const double gap = std::fabs(outside(belly, q10(body[i].x), q10(body[i].y)));
        check(gap < 0.1, "the belly leaves a gap at the body's edge", at + i, gap);
    }
}

// The highest the bird and its tail reach.
double highest(const chirp::Frame& frame) {
    double top = 999;
    const auto reach = [&](int n, double x, double y) {
        const auto& node = frame.nodes[n];
        const double at = q10(node.y) + x * q10(node.b) + y * q10(node.d);
        top = at < top ? at : top;
    };
    for (int p = 0; p < 3; ++p)
        for (const auto& point : frame.paths[p].points) reach(p, q10(point.x), q10(point.y));
    for (int n = 21; n < 24; ++n)
        for (int side : {-5, 0, 5}) reach(n, side ? 58 : 60, side);
    return top;
}

// The lowest: its feet, its body or a feather's end.
double lowest(const chirp::Frame& frame) {
    double low = -999;
    const auto reach = [&](int n, double x, double y) {
        const auto& node = frame.nodes[n];
        const double at = q10(node.y) + x * q10(node.b) + y * q10(node.d);
        low = at > low ? at : low;
    };
    for (int p = 0; p < 3; ++p)
        for (const auto& point : frame.paths[p].points) reach(p, q10(point.x), q10(point.y));
    for (int n = 21; n < 24; ++n)
        for (int side : {-5, 0, 5}) reach(n, side ? 58 : 60, side);
    for (int n : {9, 10}) reach(n, -6, 5), reach(n, 3, 5);
    return low;
}

// The same picture, whatever hidden elements hold.
bool alike(const chirp::Frame& a, const chirp::Frame& b) {
    for (int n = 0; n < 30; ++n) {
        if (a.nodes[n].paint != b.nodes[n].paint) return false;
        if (a.nodes[n].paint != opxy::draw::Paint::hidden && std::memcmp(&a.nodes[n], &b.nodes[n], sizeof a.nodes[n])) return false;
    }
    for (int p = 0; p < 3; ++p)
        if (std::memcmp(a.paths[p].points, b.paths[p].points, sizeof a.paths[p].points)) return false;
    return true;
}

int changed(const chirp::Frame& a, const chirp::Frame& b) {
    int count = 0;
    for (int n = 0; n < 30; ++n) {
        const bool reshaped = n < 3 && a.paths[n].key != b.paths[n].key;
        count += reshaped || std::memcmp(&a.nodes[n], &b.nodes[n], sizeof a.nodes[n]) != 0;
    }
    return count;
}

// Song 0 leaves the branch bare; the first leaf is whole by 0.05, as the rest follow.
void bare() {
    for (double song : {0.0, 0.05}) {
        Screen s;
        s.set(3, song, 0.5, 0);
        s.settle();
        int open = 0;
        for (int leaf = 11; leaf < 21; ++leaf) open += s.frame.nodes[leaf].paint != opxy::draw::Paint::hidden;
        check(open == (song > 0), "the wrong leaves are out", song, open);
        const double size = std::hypot(q10(s.frame.nodes[11].a), q10(s.frame.nodes[11].b));
        if (song > 0) check(size > 0.98, "the first leaf stays small", song, size);
    }
}
}

int main() {
    bare();
    for (int bird = 0; bird < 8; ++bird)
        for (int swoop = 0; swoop <= 8; ++swoop)
            for (int rasp = 0; rasp <= 8; ++rasp)
                for (int loud : {0, 100}) {
                    Screen s;
                    s.set(bird, rasp / 8.0, swoop / 8.0, rasp / 8.0);
                    s.arrive(loud);
                    drawable(s, bird * 10000 + swoop * 1000 + rasp * 100);
                    fits(s, bird, bird * 10000 + swoop * 1000 + rasp * 100);
                }
    // From each bird to every other: the first hops, dives off the branch and is
    // gone below the screen before the other drops in from beyond the top right,
    // down onto the branch where it rests.
    for (int from = 0; from < 8; ++from)
        for (int to = 0; to < 8; ++to) {
            if (from == to) continue;
            const int at = from * 10 + to;
            const double swoop = to % 3 / 2.0, rasp = from % 2;
            Screen s, rest;
            s.set(from, 0.5, swoop, rasp);
            s.settle();
            rest.set(to, 0.5, swoop, rasp);
            rest.settle();
            const opxy::i32 perch = s.frame.nodes[0].y;
            s.set(to, 0.5, swoop, rasp);
            bool swapped = false;
            double hop = 0;
            int frames = 0;
            for (; frames < 200 && !alike(s.frame, rest.frame); ++frames) {
                const chirp::Frame last = s.frame;
                s.draw(0.005);
                check(opxy::draw::valid(s.frame), "invalid jump", at, frames);
                check(changed(last, s.frame) <= 20, "a jump redraws too much", at, changed(last, s.frame));
                for (int n = 11; n < 21; ++n) check(!std::memcmp(&s.frame.nodes[n], &last.nodes[n], sizeof last.nodes[n]), "the leaves jump", at, n);
                check(s.frame.nodes[28].y == 0 && s.frame.nodes[29].y == 0, "the branch jumps", at);
                check(s.frame.nodes[3].paint == opxy::draw::Paint::hidden || s.frame.nodes[26].paint == opxy::draw::Paint::hidden, "two beaks at once", at);
                check(swapped || last.paths[0].key != s.frame.paths[0].key || highest(s.frame) > 22, "a bird jumping off meets the header", at, highest(s.frame));
                if (last.paths[0].key != s.frame.paths[0].key) {
                    check(!swapped, "the bird changes twice", at);
                    swapped = true;
                    check(highest(last) > 200 && lowest(s.frame) < 0, "the bird changes in sight", at, lowest(s.frame));
                    check(s.frame.nodes[0].x > rest.frame.nodes[0].x + 100 * 1024, "the new bird is not at the right", at);
                } else if (swapped) {
                    check(s.frame.nodes[0].y >= last.nodes[0].y && s.frame.nodes[0].x <= last.nodes[0].x, "the new bird turns back", at, frames);
                    check(s.frame.nodes[0].y <= perch, "the new bird falls past the branch", at, frames);
                }
                const double up = q10(perch - s.frame.nodes[0].y);
                if (!swapped) hop = up > hop ? up : hop;
            }
            check(swapped && hop > 8, "no jump", at, hop);
            check(frames > 60 && frames < 100, "a jump takes too long, or no time", at, frames * 0.005);
            drawable(s, at);
        }
    // Turned on in mid-jump, it ends on the last bird; turned back, on the first.
    for (int last : {6, 2}) {
        Screen s, rest;
        s.set(2, 0.4, 0.5, 0);
        s.settle();
        for (int bird : {3, 4, 5, last}) {
            s.set(bird, 0.4, 0.5, 0);
            s.draw(0.03);
        }
        s.settle();
        rest.set(last, 0.4, 0.5, 0);
        rest.settle();
        check(alike(s.frame, rest.frame), "the wrong bird lands", last);
    }

    // With reduced motion, or on another track, the other bird is simply there.
    for (int reduced : {0, 1}) {
        Screen s, rest;
        s.settle();
        rest.set(6, 0.4, 0.5, 0);
        rest.settle();
        s.set(6, 0.4, 0.5, 0);
        if (reduced) s.raw.reduced_motion = 1;
        else s.raw.track = 1;
        s.draw(0.03);
        check(!std::memcmp(s.frame.paths[0].points, rest.frame.paths[0].points, sizeof rest.frame.paths[0].points), "the bird jumps", reduced);
        check(s.frame.nodes[0].x == rest.frame.nodes[0].x, "the bird is in a jump", reduced);
    }

    // At rest nothing is redrawn; while it sings, the bird alone.
    Screen s;
    s.settle();
    chirp::Frame before = s.frame;
    s.draw(0.03);
    check(changed(before, s.frame) == 0, "an idle screen redraws", changed(before, s.frame));
    int most = 0;
    for (int i = 0; i < 90; ++i) {
        before = s.frame;
        s.draw(0.03, i % 5 < 2 ? 90 : 0);
        const int now = changed(before, s.frame);
        most = now > most ? now : most;
        check(before.paths[0].key == s.frame.paths[0].key, "singing reshapes the outlines");
    }
    check(most > 0 && most <= 20, "singing redraws too much, or nothing", most);

    // The beak: shut in silence, open with a chirp, shut again after it, even
    // when the voices simply stop.
    s.settle();
    const auto gape = [&s] { return std::fabs(std::atan2(s.frame.nodes[3].b, s.frame.nodes[3].a) - std::atan2(s.frame.nodes[4].b, s.frame.nodes[4].a)) * 57.3; };
    check(gape() < 1, "the beak rests open", gape());
    s.draw(0.03, 90);
    check(gape() > 30, "the beak stays shut", gape());
    s.settle();
    check(gape() < 1, "the beak stays open", gape());

    // The owl's beak faces us: its lower half drops to sing, and it has no other.
    Screen owl;
    owl.set(7, 0.4, 0.5, 0);
    owl.settle();
    const auto dropped = [&owl] { return q10(owl.frame.nodes[25].y - owl.frame.nodes[26].y); };
    const double shut = dropped();
    check(shut < 0, "the owl's beak rests open", shut);
    check(owl.frame.nodes[3].paint == opxy::draw::Paint::hidden, "the owl has two beaks");
    check(s.frame.nodes[26].paint == opxy::draw::Paint::hidden, "the robin has two beaks");
    before = owl.frame;
    owl.draw(0.03, 90);
    check(dropped() > shut + 8, "the owl's beak stays shut", dropped());
    check(changed(before, owl.frame) <= 20, "the owl redraws too much", changed(before, owl.frame));
    owl.settle();
    check(dropped() == shut, "the owl's beak stays open", dropped());

    // The entrance: all of it starts below the screen, rises without a bounce and
    // is still within 300 ms. The leaves open last, one after another.
    for (int bird = 0; bird < 8; ++bird) {
        Screen rest, s;
        rest.set(bird, 1, 1, 0.5);
        rest.settle();
        s.set(bird, 1, 1, 0.5);
        s.draw(0.03);
        int open = 0;
        for (int p = 0; p < 3; ++p)
            for (const auto& point : s.frame.paths[p].points) {
                const auto& node = s.frame.nodes[p];
                check(q10(node.y) + q10(point.x) * q10(node.b) + q10(point.y) * q10(node.d) > 220, "the bird starts on the screen", bird, p);
            }
        check(q10(s.frame.nodes[28].y) > 60 && q10(s.frame.nodes[29].y) > 60, "the branch starts on the screen", bird);
        for (int leaf = 11; leaf < 21; ++leaf) check(s.frame.nodes[leaf].paint == opxy::draw::Paint::hidden, "a leaf is open at the start", leaf);
        for (int i = 1; i <= 30; ++i) {
            before = s.frame;
            s.draw(0.01);
            check(opxy::draw::valid(s.frame), "invalid entrance", bird, i);
            for (int n : {0, 9, 21, 28, 29}) {
                check(s.frame.nodes[n].y <= before.nodes[n].y, "the entrance bounces", n, i);
                check(s.frame.nodes[n].y >= rest.frame.nodes[n].y, "the entrance overshoots", n, i);
            }
            int now = 0;
            for (int leaf = 11; leaf < 21; ++leaf) now += s.frame.nodes[leaf].paint != opxy::draw::Paint::hidden;
            check(now >= open && now <= open + 2, "the leaves open together", i, now);
            open = now;
            if (i == 22) check(s.frame.nodes[0].y == rest.frame.nodes[0].y, "the bird is late", bird);
        }
        check(open == 10, "a leaf stays shut", bird, open);
        check(changed(s.frame, rest.frame) == 0, "the entrance ends elsewhere", bird, changed(s.frame, rest.frame));

        // Notes and controls leave it alone; another track, or coming back, plays it again.
        s.draw(0.03, 90);
        s.set(bird, 1, 0, 0.5);
        s.draw(0.03);
        check(s.frame.nodes[28].y == rest.frame.nodes[28].y, "a control replays the entrance", bird);
        s.raw.track = 1;
        s.draw(0.03);
        check(q10(s.frame.nodes[28].y) > 60, "another track has no entrance", bird);
        s.settle();
        display_reset(s.state);
        s.draw(0.03);
        check(q10(s.frame.nodes[28].y) > 60, "coming back has no entrance", bird);
    }

    // Reduced motion shows the end state at once.
    Screen still;
    still.raw.reduced_motion = 1;
    still.draw(0.03);
    check(still.frame.nodes[28].y == 0, "reduced motion has an entrance");
    still.set(7, 1, 1, 1);
    still.draw(0.03);
    before = still.frame;
    still.draw(0.03);
    check(changed(before, still.frame) == 0, "reduced motion still moves");
    return failures ? 1 : 0;
}
