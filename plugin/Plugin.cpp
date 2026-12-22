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
        {{"slice", "Slice", 0, 4, 2, Unit::Choice, 0, kSlice}, {"repeats", "Repeats", 1, 8, 3, Unit::Count}, {"pitch", "Pitch", -12, 12, 0, Unit::Semi}, {"gate", "Gate", 0.1f, 1, 0.9f},
         {"chance", "Chance", 0, 1, 0.3f}, {"fade", "Fade", 0.5f, 30, 3, Unit::Ms, 5}, {"trick", "Trick", 0, 3, 0, Unit::Choice, 0, kTrick}, {"mix", "Mix", 0, 1, 1}},
        -1, "", {SLICE, REPEATS, PITCH, CHANCE, MIX}, {SLICE, REPEATS, PITCH, GATE, CHANCE, FADE, TRICK, MIX},
        {{"INIT", {}},
         {"HOLD YOUR BREATH", {{SLICE, 1}, {REPEATS, 2}, {CHANCE, 0.25f}, {TRICK, 0}}},
         {"CLIMBING STUTTER", {{SLICE, 3}, {REPEATS, 6}, {PITCH, 2}, {CHANCE, 0.4f}, {TRICK, 1}, {GATE, 0.8f}}},
         {"THE POWER GOES OUT", {{SLICE, 1}, {REPEATS, 4}, {CHANCE, 0.3f}, {TRICK, 3}, {FADE, 8}}}}};
    return s;
}
namespace
{
struct Hiccup : Engine {
    double sr = 48000; std::vector<float> b[2]; long long w = 0; int mask = 0; int trick = 0, reps = 1, sliceN = 1, len = 1, run = 0, cell = -1; long long start = 0, lastSlot = -999999; double tape = 0; Smooth sMix; float peak[16] = {}, wet = 0;
    void prepare(double r, int) override { sr = r; int n = 1; while (n < sr * 12) n <<= 1; mask = n - 1; for (auto &q : b) q.assign((size_t)n, 0); sMix.prepare(sr); reset(); }
    void reset() override { for (auto &q : b) std::fill(q.begin(), q.end(), 0.0f); w = 0; trick = 0; lastSlot = -999999; sMix.first = true; wet = 0; cell = -1; std::fill(peak, peak + 16, 0.0f); }
    static unsigned dice(long long i) { unsigned x = (unsigned)(i & 63) * 2654435761u + 0x9E3779B9u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; x *= 3266489917u; return x ^ (x >> 16); }
    float at(int c, double pos) const { const long long k = (long long)std::floor(pos); const float t = (float)(pos - (double)k); const auto v = [&](long long j) { return b[c][(size_t)((k + j) & mask)]; }; const float y0 = v(-1), y1 = v(0), y2 = v(1), y3 = v(2); return (((0.5f * (y3 - y0) + 1.5f * (y1 - y2)) * t + (y0 - 2.5f * y1 + 2 * y2 - 0.5f * y3)) * t + 0.5f * (y2 - y0)) * t + y1; }
    void process(float *L, float *R, int n, const float *p, const Host &h) override
    {
        static const double sl[] = {1, 0.5, 0.25, 0.125, 0.0625}; const double q = sl[(int)(p[SLICE] + 0.5f)], per = h.bpm / (60 * sr); const float fd = std::max(8.0f, p[FADE] * 0.001f * (float)sr); const float kw = coef(1.5f, sr);
        for (int i = 0; i < n; i++) {
            const double pq = h.ppq + i * per; const long long slot = (long long)std::floor(pq / q + 1e-9);
            b[0][(size_t)(w & mask)] = L[i]; b[1][(size_t)(w & mask)] = R[i];
            if (slot != lastSlot) {
                /* a new slice: may something happen? (not while something is still going on; a jump in the song ends it) */
                const bool jump = slot != lastSlot + 1; lastSlot = slot; if (jump) trick = 0;
                if (trick == 0 || run >= len) {
                    trick = 0; const unsigned d = dice(slot);
                    if ((float)(d & 0xffff) / 65536.0f < p[CHANCE]) {
                        const int kind = (int)(p[TRICK] + 0.5f); trick = kind ? kind : 1 + (int)((d >> 16) % 5 < 3 ? 0 : (d >> 16) % 5 == 3 ? 1 : 2);
                        reps = (int)(p[REPEATS] + 0.5f); if (kind == 0 && trick == 1) reps = 1 + (int)((d >> 20) % (unsigned)reps); sliceN = std::max(16, std::min(mask / 10, (int)(q / per + 0.5))); len = sliceN * (trick == 1 ? reps + 1 : trick == 2 ? 1 : std::max(2, reps)); run = 0; start = w; tape = 0;
                    }
                }
            }
            float out[2] = {L[i], R[i]}, e = 0;
            if (trick && run < len) {
                const int k = run / sliceN, r = run - k * sliceN; const float inE = std::min(1.0f, (float)(r + 1) / fd);
                if (trick == 1) {       /* the first time it is simply heard (and recorded), then it comes again and again */
                    if (k > 0) { const double rate = std::exp2((double)p[PITCH] * (k) / 12), pos = r * rate; const float end = (float)sliceN * p[GATE]; const double room = std::min((double)end, (double)sliceN / rate); e = inE * clamp((float)(room - r) / fd, 0, 1); for (int c = 0; c < 2; c++) out[c] = pos < sliceN ? at(c, (double)start + pos) * e : 0; e = 1; }
                } else if (trick == 2) { const float a = inE * clamp((float)(sliceN - r) / fd, 0, 1); for (int c = 0; c < 2; c++) out[c] = at(c, (double)start - 1 - r) * a; e = 1; }
                else { const float t = (float)run / (float)len, sp = std::pow(1 - t, 1.6f); tape += sp; const float a = clamp((float)(len - run) / (0.12f * (float)len), 0, 1); for (int c = 0; c < 2; c++) out[c] = at(c, (double)start - 2 + tape) * a; e = 1; }
                if (++run >= len) trick = 0;
            }
            wet = e + kw * (wet - e); const float k = sMix(p[MIX]);
            /* after a trick the live sound fades back in: no click */
            const float back = e > 0 ? 1.0f : 1 - 0.999f * (wet > 0.001f ? wet : 0.0f);
            for (int c = 0; c < 2; c++) { float &x = c ? R[i] : L[i]; x = x + k * (out[c] * back - x); }
            const int now = (int)((long long)std::floor(pq * 4) & 15); if (now != cell) { cell = now; peak[now] = 0; m[(size_t)now + 16] = 0; } peak[now] = std::max(peak[now], std::fabs(L[i])); if (e > 0) m[(size_t)now + 16] = (float)trick; w++;
        }
        for (int k = 0; k < 16; k++) m[(size_t)k] = peak[k]; m[32] = (float)((h.ppq + n * per) * 4 - std::floor((h.ppq + n * per) / 4) * 16); m[33] = (float)trick; m[34] = (float)(run / std::max(1, sliceN));
    }
};
} // namespace
std::unique_ptr<Engine> fxMakeEngine() { return std::make_unique<Hiccup>(); }
