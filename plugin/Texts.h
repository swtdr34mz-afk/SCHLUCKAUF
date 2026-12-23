/* the tooltips and the short offline manual */
#pragma once
#include "SwtdHelp.h"
static const swtd::TipText kTips[] = {
    { "SLICE", u8"How long one hiccup is." },
    { "REPEATS", u8"How often a slice comes again, and how long a tape stop takes." },
    { "PITCH", u8"Every repeat goes up or down by this." },
    { "GATE", u8"How much of every repeat is heard." },
    { "CHANCE", u8"How often something happens. 100 %: all the time." },
    { "FADE", u8"How long the crossfade at every cut is. Longer is softer." },
    { "TRICK", u8"ALL, or only STUTTER, REVERSE or TAPE STOP." },
    { "MIX", u8"Dry to wet." },
    { "DISPLAY", u8"One bar. What jumps stutters, what sinks is the tape stopping." },
    { "PRESET", u8"Click: the list, save and folder. The arrows: the one before, the next." },
    { "PRO", u8"Every control. The same sound, only more knobs." },
};
static const swtd::ManLine kManual[] = {
    { 'P', u8"Hiccups in time with the song: stutter, reverse and tape stop.", u8"" },
    { 'H', u8"Hic in 10 seconds", u8"" },
    { 'R', u8"STEP 1", u8"Load it on drums, a vocal or a whole beat (maker swtdr34mz)." },
    { 'R', u8"STEP 2", u8"Press play and turn CHANCE up." },
    { 'R', u8"STEP 3", u8"SLICE 1/32 and PITCH up for risers." },
    { 'H', u8"Good to know", u8"" },
    { 'P', u8"The dice are tied to the position in the song: the same place always hiccups the same way, so your bounce sounds like your session.", u8"" },
    { 'P', u8"With the song stopped you can still play through it live: it begins with your first sound and rests after a bar of silence.", u8"" },
    { 'H', u8"Good to know", u8"" },
    { 'P', u8"Right-click a knob for MIDI Learn. Double-click: back to the default. Cmd/Ctrl-click: type a value. Shift while turning: fine.", u8"" },
    { 0, nullptr, nullptr },
};
