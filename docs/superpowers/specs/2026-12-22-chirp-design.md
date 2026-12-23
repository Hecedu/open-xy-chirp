# Chirp design

Approved 2026-12-22, with one change from the user: the bird and branch sit at
the right of the screen.

**Why:** an instrument that plays realistic bird calls, on the latest staging SDK
(`1fe9daff`).

**Goals:** realistic chirps; a bird on a branch; four sonically distinct encoders;
under 150 KiB of module memory; under 3.5% CPU per voice, average and worst block.

**Not goals:** recordings, a background soundscape, reverb, filters or LFOs (the
OP-XY has those).

## Approaches

| Way | Trade-off |
| --- | --- |
| **Generated calls (chosen)** | Small, playable at any pitch, never repeats exactly. Realism depends on the call shapes. |
| Recorded calls | Realistic at once, but large, and identical every time. |
| Full physical model of the throat | Truest, but costly on this processor and hard to keep in tune. |

## Sound

Each key plays a call tuned to that note, moved up by whole octaves to where the
bird sings. A held key keeps singing with small differences. Letting go finishes
the current chirp. Each chirp is a pitch and loudness gesture, played by two
sources, as a bird's two-sided voice organ does.

| Encoder | Range | Default |
| --- | --- | --- |
| Bird | Eight birds, highest voice to lowest | A clean, tuneful bird |
| Song | One chirp, a phrase, a fast trill | A short phrase |
| Swoop | Steady notes exactly on the key, natural at the middle, wild dives | Middle |
| Rasp | Pure whistle, then harmonics and a second voice, then buzz and breath | 0 |

## Screen

The branch enters from the right edge. The bird perches on the right, facing left
into open black space. Bird changes its shape, Song adds leaves, Swoop leans the
body and lifts the tail, Rasp ruffles the feathers. The beak opens with each
chirp actually sounding. It is still when nothing plays.

## Left to the builder

Which eight birds, their call shapes, presets, greys and exact proportions.
