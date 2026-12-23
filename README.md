# Chirp

A synth for the OP-XY that sings like birds. Every call is synthesized as it
plays; there are no recordings. A key plays a call tuned to its note, raised by
octaves to where that bird sings. Holding the key keeps it singing, never quite
the same way twice; letting go lets it finish its chirp.

![Chirp's screen: a robin singing on a leafy branch, with Bird, Song, Swoop and Rasp along the top](docs/media/chirp.png)

| Encoder | Sound | Screen |
| --- | --- | --- |
| **Bird** | Eight birds: Wren, Finch, Lark, Robin, Piha, Veery, Cuco (cuckoo), Owl | The bird jumps off the branch, and the next jumps in |
| **Song** | One chirp, through phrases, to a fast trill | Leaves grow on the branch |
| **Swoop** | How far each chirp's pitch travels: steady notes, natural at the middle, wild dives | The bird leans, and its tail lifts and fans out |
| **Rasp** | A pure whistle, then harmonics and a second voice, then buzz and breath | Its feathers ruffle and its tail spreads |

The beak opens with each chirp that sounds. Ten presets start from these.

![The eight birds: Wren, Finch, Lark, Robin, Piha, Veery, Cuco and Owl](docs/media/chirp-birds.png)

Screens are from the web preview; the OP-XY uses its own font.

Opening the page, or another track, starts a short entrance: the branch rises
from below with the bird close behind, there in 200 ms, and the leaves open one
after another. Reduced motion skips it.

| File | Holds |
| --- | --- |
| `songs.h` | The eight birds' calls |
| `engine.cpp`, `core.h` | The voice |
| `shapes.h`, `display.cpp`, `display.h` | The birds' outlines, and the screen's motion |
| `generate_panel.py` | Writes `panel.svg.fragment`; run it after changing an outline |
| `docs/superpowers/` | The design and its plan |

## Develop

Keep the [SDK](https://github.com/etcetc000/open-xy) beside this repository as
`../open-xy`, on `staging`; adjust the commands if yours is elsewhere. The
[first-machine guide](https://github.com/etcetc000/open-xy/blob/staging/docs/first-machine.md)
covers prerequisites. Read the
[core machines](https://github.com/etcetc000/open-xy-core-machines) as worked
examples and the [machine API](https://github.com/etcetc000/open-xy/blob/staging/docs/api.md)
for the supported interfaces. Follow the
[UX conventions](https://github.com/etcetc000/open-xy/blob/staging/docs/ux.md);
Macro Osc is the two-page reference. Synth starters with five to eight controls
use the [shared header](https://github.com/etcetc000/open-xy/blob/staging/docs/display.md#two-page-header):
keep its SVG block. Edit labels, units and captions in `definition.json`.
Generated control IDs, typed getters and captions come from that file alone.
Run `python ../open-xy/sdk.py definition generate --machine .` to refresh
editor completion under `.opxy/generated` after editing controls.
Builds regenerate parameters independently.
Columns without alternates repeat the same saved parameter on both rows.
If the SDK lacks a service, [prototype it locally](https://github.com/etcetc000/open-xy/blob/staging/docs/extensions.md#local-platform-extensions)
and propose it through an [SDK request](https://github.com/etcetc000/open-xy/issues/new?template=sdk-request.yml).
Agent instructions are in [AGENTS.md](AGENTS.md).

Build and audition the synth in the browser:

```sh
python ../open-xy/sdk.py preview --machine . --out ../previews/chirp-001
python ../open-xy/tools/serve_harness.py --preview ../previews/chirp-001
```

For synth previews, the workbench's **Graphics** selector compares Colorful and
Grayscale with the same sound and animation code. To control grayscale yourself,
declare `"graphics": {"grayscale": "panel.grayscale.svg.fragment"}`
in machine.json and supply that SVG fragment. Follow the SDK's
[grayscale artwork contract](https://github.com/etcetc000/open-xy/blob/staging/docs/display.md#grayscale-artwork).
Already-grayscale originals remain unchanged; without a variant, the installer
converts colors automatically. Effects retain their stock screens.

```sh
python ../open-xy/sdk.py test --machine . --cxx clang++ --host-cxx g++
```

`tests/sound.cpp` checks tuning, level, aliasing, clicks and that the birds and
encoders differ; `tests/display.cpp` checks the outlines, the bird's place and
its beak. Keep generated output outside this
repository. The generated workflow checks source, sound tests and synth previews
on Linux, and compiles the native module on Windows; it never uses a device.
Its `OPEN_XY_REF` pins the SDK commit this release was built with.

## Hardware and publication

Check the machine on the device with [QA.md](QA.md): one pass, top to bottom,
in one project. Host tests can't hear the sound or see the screen. Keep it in
step with the machine: its controls, and sections for its own behavior.

Follow the SDK's [firmware build guide](https://github.com/etcetc000/open-xy/blob/staging/docs/build.md)
and [hardware profiling workflow](https://github.com/etcetc000/open-xy/blob/staging/docs/profiling.md).
Keep firmware and stock content outside every checkout. Commit the machine,
build with profiling enabled, install when authorized and collect a run
(see its "Collect a run" section). Run `sdk.py profile report` and inspect both
average CPU (`block_percent`) and worst observed block CPU (`peak_percent`).
The peak is the largest measured block across all settings and captures, never
an average of peaks. A clipped peak cannot be published as an exact measurement.
Aim for at most 3.5% of the block budget for both average and peak CPU;
exceeding either recommendation warns but does not reject the submission.
The host estimate printed by `test` cannot substitute for those measurements.

For the builder, follow [catalog submission](https://github.com/etcetc000/open-xy/blob/staging/docs/catalog.md#submit-a-machine).
Every new or changed draft/published entry needs a hardware CPU record tied to
its pinned commit, including average and peak CPU. Copy the complete `cpu` member
from the generated `catalog-cpu.json` into the catalog entry before submitting.
Existing captures can be reprocessed offline to add the peak; no new device run
is needed if the exact source and measured package still match.
Hardware validation may be performed by a maintainer if you
do not own an XY. Publication remains pending until that evidence is available.

Chirp is covered by [LICENSE](LICENSE). Preserve notices for
code you reuse and include the licences of any dependencies or ports.
