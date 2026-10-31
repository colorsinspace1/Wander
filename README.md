# Wander

A generative instrument for the Teenage Engineering OP–XY, built with the
unofficial [Open-XY SDK](https://github.com/etcetc000/open-xy). Hold a key and ten
of Colors In Space's key sounds wander in a scale of their own, from the key you
hold. After Mutable Instruments' Marbles. By Colors In Space.

| Page 1 | |
| --- | --- |
| **Sound** | key 1 .. key 10 |
| **Rate** | how often the line steps, from every 4 s to 20 a second |
| **Chance** | how many of those steps sound |
| **Scale** | minor, dorian, harmonic minor, phrygian, lydian, major, major pentatonic, minor pentatonic |

| Page 2 (press) | |
| --- | --- |
| **Deja vu** | as on Marbles: 0 always new notes, full loops the last Length steps |
| **Length** | the looped phrase, 1 to 16 steps |
| **Spread** | how far it roams: 1 to 4 octaves |
| **Jitter** | loosens the timing: each step lands up to a quarter step early or late |

The screen is an orrery: the key you hold is the sun, each ring an octave, the
scale's notes lit at their clock positions, and a marble landing on each note as it
sounds. Screen and sound follow the same line
(`journey.h`), so they stay in step without hearing each other; with a chord held,
the screen follows the first key, and every key plays the same line from its own root.

The first note is always the key you hold. Hold a chord and each key wanders on
its own. The amp envelope's release sets how long a line keeps going after you let go.

The sounds are stored two octaves up (11,025 Hz) as 8-bit mu-law, the old
sampler trick, and pitched back down as they play: about 435 KB for all ten.
`tools/make_samples.py` makes `samples.h` from the original recordings.

## Licence

MIT, see [LICENSE](LICENSE). The key sounds are © Colors In Space, included for use in this instrument.
