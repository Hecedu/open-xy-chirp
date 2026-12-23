"""Writes panel.svg.fragment: Chirp's artwork, its outlines as display.cpp first draws them.

    python generate_panel.py --sdk ../open-xy

--sheet also writes a contact sheet of the controls, for review at actual size.
"""
import argparse
import json
import math
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent
# Shades that touch stay apart without outlines: white is the beak's and eyes', the
# leaves are dimmer than the breast, and the wing is darker than every feather.
OUTLINES = {0: '#888888', 1: '#CCCCCC', 2: '#4E4E4E'}


def outline(points):
    return 'M' + ' L'.join('%.4g %.4g' % p for p in points) + ' Z'


def curve(y, across, down, start, end):
    """Points round the beak's end, 15 degrees apart."""
    turns = [math.radians(d) for d in range(start, end + 1, 15)]
    return [(-1.5 + across * math.cos(t), y + down * math.sin(t)) for t in turns]


def bezier(a, b, c, d):
    """Six points along a cubic curve, without its last."""
    return [tuple(a[k] * (1 - t) ** 3 + 3 * b[k] * t * (1 - t) ** 2 + 3 * c[k] * t * t * (1 - t) + d[k] * t ** 3 for k in (0, 1))
            for t in (i / 6 for i in range(6))]


def leaf():
    return outline([(0, 0), (4, -1.2), (9, -5), (15, -6.6), (21, -5), (28, -0.8), (28, 0.2), (21, 4), (15, 5.2), (9, 4), (4, 1.2)])


def shapes():
    """Every animated element as (element, its attributes), before its transform."""
    out = {i: ('path', {'fill': c, 'stroke': c, 'stroke-width': '0.5'}) for i, c in OUTLINES.items()}
    # The beak, rounded where it sits on the face: a light upper half over the
    # greyer lower one, which reaches up behind it so no gap shows between them.
    upper = [(-12.8, -1.5), (-3.9, -4.1)] + curve(0.5, 5.1, 4.75, -90, 0) + [(-10, 0.7), (-19, 0.8), (-19, 0.4)]
    lower = [(-17.2, 0.3)] + curve(0.3, 5, 4.8, 0, 90) + [(-8, 4.2), (-17.2, 1.8)]
    out[3] = ('path', {'d': outline(upper), 'fill': '#FFFFFF'})
    out[4] = ('path', {'d': outline(lower), 'fill': '#ACACAC'})
    # The owl's, from the front: a hooked drop shaded down one side, the dark of its
    # open mouth (10 px tall before display.cpp sizes it) and its lower half.
    right = bezier((0, -10), (4.5, -10), (6.5, -6), (6, -1.5)) + bezier((6, -1.5), (5.5, 3), (2.5, 6.5), (0, 10))
    ridge = bezier((0, 10), (1.6, 4), (1.6, -4), (0, -10))
    jaw = [(1.5, 0.9), (3, 0.6)] + bezier((4.1, 0), (4.3, 6), (2.2, 10), (0, 10))
    out[24] = ('path', {'d': outline([(-5, 0), (5, 0), (3.9, 10), (-3.9, 10)]), 'fill': '#111111'})
    out[25] = ('path', {'d': outline(jaw + [(0, 10)] + [(-x, y) for x, y in reversed(jaw)]), 'fill': '#D4D4D4'})
    out[26] = ('path', {'d': outline(right + [(0, 10)] + [(-x, y) for x, y in reversed(right[1:])]), 'fill': '#FFFFFF'})
    out[27] = ('path', {'d': outline(right + ridge), 'fill': '#C4C4C4'})
    for i in (5, 6):
        out[i] = ('circle', {'cx': '0', 'cy': '0', 'r': '5', 'fill': '#FFFFFF', 'stroke': '#FFFFFF', 'stroke-width': '0.5'})
    for i in (7, 8):
        out[i] = ('circle', {'cx': '0', 'cy': '0', 'r': '5', 'fill': '#000000', 'stroke': '#000000', 'stroke-width': '0.5'})
    for i in (9, 10):
        out[i] = ('path', {'d': 'M-1.5 -14 L1.5 -14 L1.5 -1 L4 2 L3 5 L0 3 L-6 5 L-7 3 L-1.5 -1 Z', 'fill': '#AAAAAA', 'stroke': '#AAAAAA', 'stroke-width': '0.5'})
    for i in range(10):
        colour = '#A5A5A5' if i % 3 != 1 else '#777777'
        out[11 + i] = ('path', {'d': leaf(), 'fill': colour, 'stroke': colour, 'stroke-width': '0.5'})
    # Tail feathers, 60 px long before display.cpp sizes them, lowest first.
    for i, colour in enumerate(('#E2E2E2', '#AAAAAA', '#626262')):
        out[21 + i] = ('path', {'d': 'M0 -3 L20 -4.4 L42 -5.6 L53 -5.4 L58 -3.4 L60 0 L58 3 L52 5 L40 5.4 L20 4.4 L0 3 Z',
                                'fill': colour, 'stroke': colour, 'stroke-width': '0.5'})
    for i, (d, colour) in enumerate(BRANCH):
        out[28 + i] = ('path', {'d': d, 'fill': colour, 'stroke': colour, 'stroke-width': '0.5'})
    return out


BRANCH = [
    # A side twig, then the branch, thinning from the right edge to its tip.
    ('M344 178 L326 184 L306 193 L288 199 L276 201 L276 199 L287 196.5 L304 189 L322 179 L336 174 Z', '#4A4A4A'),
    ('M484 170 L450 172 L410 172 L370 173 L330 172 L296 170 L262 168 L236 165 L208 160.5 L208 162.5 L234 169 L262 174'
     ' L296 178 L330 182 L370 184 L410 185 L450 186 L484 188 Z', '#4A4A4A'),
]


def attributes(values):
    return ' '.join('%s="%s"' % item for item in values.items())


def elements(frame, prefix='chirp_', at=None):
    """The panel's elements in drawing order, posed as `frame`."""
    drawn, art = [], shapes()
    def node(i):
        kind, values = art[i]
        if i < 3:
            p = frame['paths'][i]
            values = {'d': 'M' + ' L'.join('%.4g %.4g' % tuple(q) for q in p) + ' Z', **values}
        pose = frame['nodes'][i]
        if at is None:
            transform = 'matrix(1 0 0 1 %g %g)' % tuple(pose[4:])
            return '<%s id="%snode_%d" transform="%s" %s/>' % (kind, prefix, i, transform, attributes(values))
        return '<%s transform="matrix(%s)" %s/>' % (kind, ' '.join('%g' % v for v in pose), attributes(values))
    behind = [11, 13, 15, 19]  # leaves behind the branch; 17 grows from the twig's tip, over it
    drawn += [node(i) for i in behind]
    drawn += [node(28), node(29)]
    drawn += [node(i) for i in range(11, 21) if i not in behind]
    drawn += [node(i) for i in (21, 22, 23, 9, 10, 0, 1, 2, 4, 3, 24, 25, 26, 27, 5, 6, 7, 8)]
    return drawn


def frames(sdk, cxx, poses):
    """display.cpp's settled frame for each (bird, song, swoop, rasp, loudness)."""
    calls = ''.join('show(%d, %g, %g, %g, %d);' % pose for pose in poses)
    source = '''#include "%s"
#include <cstdio>
static void show(int bird, double song, double swoop, double rasp, int loud) {
    Screen s; s.set(bird, song, swoop, rasp); s.settle(loud);
    std::printf("{\\"paths\\":[");
    for (int p = 0; p < 3; ++p) { std::printf(p ? ",[" : "[");
        for (int i = 0; i < 64; ++i) std::printf("%%s[%%.4f,%%.4f]", i ? "," : "", s.frame.paths[p].points[i].x / 1024.0, s.frame.paths[p].points[i].y / 1024.0);
        std::printf("]"); }
    std::printf("],\\"nodes\\":[");
    for (int n = 0; n < 30; ++n) { const auto& e = s.frame.nodes[n];
        const bool shown = e.paint != opxy::draw::Paint::hidden;
        std::printf("%%s[%%.5f,%%.5f,%%.5f,%%.5f,%%.4f,%%.4f]", n ? "," : "", shown * e.a / 1024.0, shown * e.b / 1024.0, shown * e.c / 1024.0, shown * e.d / 1024.0, e.x / 1024.0, e.y / 1024.0); }
    std::printf("]}\\n");
}
int main() { %s }
''' % (ROOT / 'tests/screen.hpp', calls)
    with tempfile.TemporaryDirectory() as folder:
        program = Path(folder) / 'frames'
        subprocess.run([cxx, '-std=c++17', '-O1', '-DOPXY_SDK_V2=1', '-x', 'c++', '-', '-I' + str(ROOT), '-I' + str(Path(sdk) / 'sdk/include'),
                        '-I' + str(ROOT / '.opxy/generated'), '-o', str(program)], input=source, text=True, check=True)
        lines = subprocess.run([str(program)], capture_output=True, text=True, check=True).stdout.splitlines()
    return [json.loads(line) for line in lines]


def sheet(sdk, cxx, poses, columns):
    out = []
    for i, frame in enumerate(frames(sdk, cxx, poses)):
        x, y = i % columns * 484, i // columns * 224
        out.append('<svg x="%d" y="%d" width="480" height="220" viewBox="0 0 480 220"><rect width="480" height="220" fill="#000"/>%s</svg>'
                   % (x, y, ''.join(elements(frame, at=True))))
    rows = (len(poses) + columns - 1) // columns
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d"><rect width="100%%" height="100%%" fill="#345"/>%s</svg>'
            % (columns * 484, rows * 224, ''.join(out)))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--sdk', default='../open-xy')
    parser.add_argument('--cxx', default='c++')
    parser.add_argument('--sheet', type=Path, help='also write a contact sheet here')
    args = parser.parse_args()
    rest = frames(args.sdk, args.cxx, [(3, 0.4, 0.5, 0, 0)])[0]
    body = '\n'.join('  ' + e for e in elements(rest))
    (ROOT / 'panel.svg.fragment').write_text(
        '<g id="chirp_panel">\n' + body +
        '\n</g>\n', encoding='utf-8')
    if args.sheet:
        poses = [(b, 0.4, 0.5, 0, 0) for b in range(8)]
        for control in range(3):
            for value in (0, 0.5, 1):
                pose = [3, 0.4, 0.5, 0, 0]
                pose[1 + control] = value
                poses.append(tuple(pose))
        poses += [(3, 0.4, 0.5, 0, 100), (7, 1, 0.5, 0, 100), (6, 1, 1, 0.5, 100)]
        args.sheet.write_text(sheet(args.sdk, args.cxx, poses, 4), encoding='utf-8')


if __name__ == '__main__':
    main()
