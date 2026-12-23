#pragma once
#include <opxy/hardware/AudioFormat.hpp>
#include "journey.h"

namespace wander {
// One sounding note: where it is in its sample, how fast it moves (Q16 sample
// frames per output frame), how loud (Q15), and which key sound it plays.
struct Head { opxy::u32 position, step; opxy::i32 gain; opxy::u32 sound; };
const unsigned heads = 10;
// A held key: its own line (journey.h) in the chosen scale.
struct Voice {
    Head head[heads];
    journey::Line line;
    opxy::u32 clock;      // output frames since the note started
    opxy::u32 next;       // when the next step is due
};
struct Shared {};
}
