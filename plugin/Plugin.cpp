/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHLUCKAUF) */
/* SCHLUCKAUF: hiccups in time with the song. At every slice CHANCE decides whether something happens: the slice stutters,
 * runs backwards, or the tape stops. The dice are tied to the position in the song, so a loop sounds the same each time. */
#include "FxCore.h"
using namespace fx;

enum { SLICE, REPEATS, PITCH, GATE, CHANCE, FADE, TRICK, MIX };
static const char *const kSlice[] = {"1/4", "1/8", "1/16", "1/32", "1/64"};
static const char *const kTrick[] = {"ALL", "STUTTER", "REVERSE", "TAPE STOP"};
const Spec &fxSpec()
{
    static const Spec s{
        "SCHLUCKAUF", "SCHLUCKAUF", "schluckauf", "STUTTER + REVERSE + TAPE STOP", 0xffff3fb4u, 3, Lay::L1,
        {{"slice", "Slice", 0, 4, 2, Unit::Choice, 0, kSlice}, {"repeats", "Repeats", 1, 8, 3, Unit::Count}, {"pitch", "Pitch", -12, 12, 0, Unit::Semi}, {"gate", "Gate", 0.1f, 1, 1},
         {"chance", "Chance", 0, 1, 0.3f}, {"fade", "Fade", 2, 60, 12, Unit::Ms, 14}, {"trick", "Trick", 0, 3, 0, Unit::Choice, 0, kTrick}, {"mix", "Mix", 0, 1, 1}},
        -1, "", {SLICE, REPEATS, PITCH, CHANCE, MIX}, {SLICE, REPEATS, PITCH, GATE, CHANCE, FADE, TRICK, MIX},
        {{"INIT", {}},
         {"HOLD YOUR BREATH", {{SLICE, 1}, {REPEATS, 2}, {CHANCE, 0.25f}, {TRICK, 0}}},
         {"CLIMBING STUTTER", {{SLICE, 3}, {REPEATS, 6}, {PITCH, 2}, {CHANCE, 0.4f}, {TRICK, 1}, {GATE, 0.8f}}},
         {"THE POWER GOES OUT", {{SLICE, 1}, {REPEATS, 4}, {CHANCE, 0.3f}, {TRICK, 3}, {FADE, 20}}}}};
    return s;
}
namespace
{
/* Every cut is a crossfade, and it is over when the beat comes: the next piece starts a FADE early, out of what was
 * recorded before it - so the first hit of a piece is heard whole and nothing ever begins or ends in the middle of a wave. */
struct Hiccup : Engine {
    struct Voice { bool on = false, up = false; double pos = 0, rate = 1; float t = 0; };
    double tail() const override { return 10; }         /* a slice goes on after the music: 1.4 s at 120 bpm, longer in a slow song */
    double sr = 48000; std::vector<float> b[2]; long long w = 0; int mask = 0; Voice v[6]; int cur = -1;    /* cur: the voice being heard, -1: the live sound (or a gap) */
    float live = 1; bool liveUp = true; int trick = 0, kind_ = 0, reps = 1, sliceN = 1, len = 1, run = 0, fd = 500, cell = -1, wrap = 0; long long lastSlot = -999999; Smooth sMix; float peak[16] = {};
    void prepare(double r, int) override { sr = r; int n = 1; while (n < sr * 12) n <<= 1; mask = n - 1; for (auto &q : b) q.assign((size_t)n, 0); sMix.prepare(sr); reset(); }
    void reset() override { for (auto &q : b) std::fill(q.begin(), q.end(), 0.0f); w = 0; trick = 0; lastSlot = -999999; sMix.first = true; cell = -1; cur = -1; live = 1; liveUp = true; for (auto &x : v) x = {}; std::fill(peak, peak + 16, 0.0f); }
    static unsigned dice(long long i) { unsigned x = (unsigned)(i & 63) * 2654435761u + 0x9E3779B9u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; x *= 3266489917u; return x ^ (x >> 16); }
    static float bend(float t) { return t * t * (3 - 2 * t); }
    float at(int c, double pos) const { const long long k = (long long)std::floor(pos); const float t = (float)(pos - (double)k); const auto z = [&](long long j) { return b[c][(size_t)((k + j) & mask)]; }; const float y0 = z(-1), y1 = z(0), y2 = z(1), y3 = z(2); return (((0.5f * (y3 - y0) + 1.5f * (y1 - y2)) * t + (y0 - 2.5f * y1 + 2 * y2 - 0.5f * y3)) * t + 0.5f * (y2 - y0)) * t + y1; }
    /* from what is heard now to: a new voice (pos, rate), the live sound, or nothing */
    void toVoice(double pos, double rate) { if (cur >= 0) v[cur].up = false; liveUp = false; int q = 0; for (int k = 0; k < 6; k++) { if (!v[k].on) { q = k; break; } if (v[k].t < v[q].t) q = k; } v[q] = {true, true, pos, rate, 0}; cur = q; }
    void toLive() { if (cur >= 0) v[cur].up = false; cur = -1; liveUp = true; }
    void toNothing() { if (cur >= 0) v[cur].up = false; cur = -1; liveUp = false; }
    void process(float *L, float *R, int n, const float *p, const Host &h) override
    {
        static const double sl[] = {1, 0.5, 0.25, 0.125, 0.0625}; const double q = sl[(int)(p[SLICE] + 0.5f)], per = h.beats(sr);
        const int whole = std::max(64, std::min(mask / 10, (int)(q / per + 0.5))), F = std::max(16, std::min((int)(p[FADE] * 0.001f * (float)sr), (int)(0.4 * whole)));
        for (int i = 0; i < n; i++) {
            const double pq = h.ppq + i * per; const long long slot = (long long)std::floor((pq + F * per) / q + 1e-9);      /* (looking a FADE ahead) */
            { const float in = w < 480 ? bend((float)w / 480) : 1.0f; b[0][(size_t)(w & mask)] = L[i] * in; b[1][(size_t)(w & mask)] = R[i] * in; }      /* (started in the middle of a sound: the recording begins softly) */
            if (slot != lastSlot && slot != lastSlot - 1) {
                /* a new slice is about to begin: may something happen? (not while something is still going on; a jump in the song ends it) */
                const bool jump = slot != lastSlot + 1; lastSlot = slot; if (jump && trick) { trick = 0; toLive(); }
                if (trick == 0 || run >= len - 64) {
                    const unsigned d = dice(slot); const bool was = trick != 0; trick = 0;
                    if ((float)(d & 0xffff) / 65536.0f < p[CHANCE]) {
                        const int kind = (int)(p[TRICK] + 0.5f); trick = kind ? kind : 1 + (int)((d >> 16) % 5 < 3 ? 0 : (d >> 16) % 5 == 3 ? 1 : 2);
                        reps = (int)(p[REPEATS] + 0.5f); if (kind == 0 && trick == 1) reps = 1 + (int)((d >> 20) % (unsigned)reps);
                        sliceN = whole; fd = F; len = sliceN * (trick == 1 ? reps + 1 : trick == 2 ? 1 : std::max(2, reps)); run = std::max(0, (int)(((pq + F * per) - (double)slot * q) / per + 0.5));     /* (0, but after a jump into the middle of a slice) */
                       
                        if (trick == 2) toVoice((double)w - 2, -1); else if (trick == 3) toVoice((double)w - 3, 1); else if (was) toLive();
                    } else if (was) toLive();
                }
            }
            /* run counts from a FADE before the slice; the recording of it begins at start */
            if (trick && run < len) {
                if (trick == 1) {       /* the first time it is simply heard (and recorded), then it comes again and again */
                    const int k = run / sliceN, r = run - k * sliceN; const double start = (double)(w - run + fd);
                    if (k > 0) {
                        const double rate = std::exp2(clamp(p[PITCH] * (float)k, -24, 24) / 12); const int stop = (int)((float)sliceN * p[GATE]);
                        if (r == 0) { toVoice(start - fd * rate, rate); wrap = 0; }
                        else if (stop < sliceN - fd / 2 && r == std::max(fd + 32, stop)) toNothing();
                        /* higher repeats are over sooner: round again, through a crossfade too */
                        else if (cur >= 0 && rate > 1.001 && v[cur].pos >= start + sliceN - fd * rate && r > fd && sliceN - r > fd && sliceN / rate > 2.5 * fd) toVoice(start - fd * rate, rate);
                        else if (cur >= 0 && rate > 1.001 && v[cur].pos >= (double)w - 4) toNothing();
                    }
                } else if (trick == 3 && cur >= 0) { const float t = (float)run / (float)len; v[cur].rate = std::pow(std::max(0.0f, 1 - t * 1.06f), 1.6f); if (run == len - std::max(fd * 3, len / 7)) toNothing(); }
                if (++run >= len) { trick = 0; toLive(); }
            }
            const float st = 1.0f / (float)std::max(16, trick ? fd : F); live = clamp(live + (liveUp ? st : -st), 0, 1);
            float out[2] = {}, sum = 0; const float gl = bend(live); sum = gl; out[0] = gl * L[i]; out[1] = gl * R[i];
            for (auto &x : v) if (x.on) { x.t = clamp(x.t + (x.up ? st : -st), 0, 1); if (x.t <= 0 && !x.up) { x.on = false; continue; } const float g = bend(x.t); sum += g; for (int c = 0; c < 2; c++) out[c] += g * at(c, x.pos); x.pos += x.rate; }
            const float k = sMix(p[MIX]); (void)sum;
            for (int c = 0; c < 2; c++) { float &x = c ? R[i] : L[i]; x += k * (out[c] - x); }
            const bool busy = trick && live < 0.5f;
            const int now = (int)((long long)std::floor(pq * 4) & 15); if (now != cell) { cell = now; peak[now] = 0; m[(size_t)now + 16] = 0; } peak[now] = std::max(peak[now], std::fabs(L[i])); if (busy) m[(size_t)now + 16] = (float)trick; w++;
        }
        for (int k = 0; k < 16; k++) m[(size_t)k] = peak[k];
        m[32] = (float)((h.ppq + n * per) * 4 - std::floor((h.ppq + n * per) / 4) * 16); m[33] = (float)trick; m[34] = (float)(run / std::max(1, sliceN));
    }
};
} // namespace
std::unique_ptr<Engine> fxMakeEngine() { return std::make_unique<Hiccup>(); }
