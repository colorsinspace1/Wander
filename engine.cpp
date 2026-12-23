#include "core.h"
#include "samples.h"
#include <opxy/math/Q31.hpp>

// Wander: a generative instrument of ten key sounds by Colors In Space, after
// Mutable Instruments' Marbles. Hold a key and it plays a line of its own in the
// chosen scale, from the key you hold (journey.h): Rate sets how often it steps,
// Chance how many of those steps sound, Deja vu and Length how much it repeats
// itself, Spread how far it roams, Jitter loosens its timing. The sounds are stored two octaves up (11,025 Hz) and 8-bit mu-law, the old
// sampler trick, and pitched back down as they play.
namespace wander {
namespace {
using opxy::i32;
using opxy::u32;

// 2^(n/12) for n = 0..48, Q16.
const u32 ratio[49] = {
    65536, 69433, 73562, 77936, 82570, 87480, 92682, 98193, 104032, 110218, 116772, 123715,
    131072, 138866, 147123, 155872, 165140, 174960, 185364, 196386, 208064, 220436, 233544, 247431,
    262144, 277732, 294247, 311744, 330281, 349920, 370728, 392772, 416128, 440872, 467088, 494862,
    524288, 555464, 588493, 623487, 660561, 699841, 741455, 785544, 832255, 881744, 934175, 989724,
    1048576};

void sound_note(Voice& v, u32 step, i32 gain, u32 sound) {
    // A free head, or else the one nearest the end of its sound (its quiet tail),
    // gives way, so ringing notes overlap rather than cut each other off.
    u32 pick = 0, least = 0xffffffffu;
    for (u32 h = 0; h < heads; ++h) {
        if (!v.head[h].step) { pick = h; break; }
        const u32 left = samples::frames[v.head[h].sound] - (v.head[h].position >> 16);
        if (left < least) { least = left; pick = h; }
    }
    Head& head = v.head[pick];
    head.position = 0;
    head.step = step;
    head.gain = gain;
    head.sound = sound;
}

}

inline void initialize(Voice& voice, Shared&, u32) { voice = Voice(); }

inline void start(Voice& voice, Shared&, u32) {
    voice = Voice();
    journey::begin(voice.line);
}

inline void destroy(Voice&, Shared&, u32) {}

inline void render(Voice& v, Shared&, u32, opxy::Output output, opxy::Parameters p, opxy::Pitch pitch) {
    const journey::Controls c = journey::controls(p);
    const u32 step_frames = journey::interval(c.rate);
    // The played key's step through each sound: increment * rate / (2^32 * root).
    const u32 base = journey::mul_shift(static_cast<u32>(pitch[0]), samples::per_increment[c.sound], 32);

    // --- Steps, on the line's clock, once a block --------------------------------
    const u32 now = v.clock;
    while (now >= journey::when(v.line, c, v.next, step_frames)) {
        v.next += step_frames;
        const journey::Step s = journey::next(v.line, c);
        if (!s.sounds) continue;
        const u32 semitones = journey::scale_notes[c.scale][s.degree % journey::scale_size[c.scale]] +
                              12u * (s.degree / journey::scale_size[c.scale]);
        const u32 step = journey::mul_shift(base, ratio[semitones > 48 ? 48 : semitones], 16);
        sound_note(v, step, s.gain, c.sound);
    }

    // --- Sound ------------------------------------------------------------------
    for (unsigned i = 0; i < opxy::block_frames; ++i) output[i] = 0;
    for (u32 h = 0; h < heads; ++h) {
        Head& head = v.head[h];
        if (!head.step) continue;
        const opxy::u8* const data = samples::data[head.sound];
        const u32 frames = samples::frames[head.sound];
        for (unsigned i = 0; i < opxy::block_frames; ++i) {
            const u32 at = head.position >> 16;
            if (at + 1u >= frames) { head.step = 0; break; }
            const i32 a = samples::mulaw_table[data[at]], b = samples::mulaw_table[data[at + 1u]];
            const i32 s = a + (((b - a) * static_cast<i32>(head.position & 0xffffu)) >> 16);   // Q15
            output[i] += (s * head.gain) >> 3;               // Q27: one note at full is a quarter scale
            head.position += head.step;
        }
    }
    // The notes of one key add up; above half scale they are held there.
    for (unsigned i = 0; i < opxy::block_frames; ++i) {
        i32 s = output[i];
        if (s > 0x40000000) s = 0x40000000;
        if (s < -0x40000000) s = -0x40000000;
        output[i] = s;
    }
    v.clock = now + opxy::block_frames;
}
}
