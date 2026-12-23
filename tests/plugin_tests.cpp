#include "fxtest.h"
enum { SLICE, REPEATS, PITCH, GATE, CHANCE, FADE, TRICK, MIX };
void pluginTests()
{
    auto v = values(); v[CHANCE] = 0; auto in = drums(48000, 3), o = run(v, in, 48000); double d = 0; for (size_t i = 0; i < in.L.size(); i++) d = std::max(d, (double)std::fabs(o.L[i] - in.L[i])); CHECK(d < 1e-6, "CHANCE 0 changes something");
    /* STUTTER: the second slice is the first again, from its first hit on (the crossfade is over when the beat comes) */
    v[CHANCE] = 1; v[TRICK] = 1; v[REPEATS] = 3; Take t; std::mt19937 g(4); std::uniform_real_distribution<float> u(-0.3f, 0.3f); float l = 0; for (int i = 0; i < 48000 * 6; i++) { l += 0.2f * (u(g) - l); t.L.push_back(l); } t.R = t.L; o = run(v, t, 48000);
    double e = 0, s = 0; for (int k = 1; k <= 3; k++) for (int i = 20; i < 5400; i++) { const double x = o.L[(size_t)(48000 + k * 6000 + i)] - t.L[(size_t)(48000 + i)]; e += x * x; s += t.L[(size_t)(48000 + i)] * t.L[(size_t)(48000 + i)]; } std::printf("  STUTTER: repeats differ from the slice by %.0f dB\n", 10 * std::log10(e / s + 1e-12)); CHECK(e < 0.001 * s, "STUTTER does not repeat");
    v[TRICK] = 2; o = run(v, t, 48000); e = s = 0; for (int i = 20; i < 5400; i++) { const double x = o.L[(size_t)(48000 + i)] - t.L[(size_t)(48000 - 1154 - i)]; e += x * x; s += o.L[(size_t)(48000 + i)] * o.L[(size_t)(48000 + i)]; } CHECK(e < 0.001 * s, "REVERSE does not run backwards (%.2f)", e / s);
    v[TRICK] = 3; v[REPEATS] = 8; o = run(v, sine(48000, 3, 1000, -6), 48000); int z1 = 0, z2 = 0; for (int i = 48000; i < 50000; i++) { z1 += o.L[(size_t)i] < 0 && o.L[(size_t)i + 1] >= 0; z2 += o.L[(size_t)i + 30000] < 0 && o.L[(size_t)i + 30001] >= 0; } std::printf("  TAPE STOP: %d waves at the start, %d later\n", z1, z2); CHECK(z2 < z1 * 0.6, "the tape does not slow down");
    /* the report "every cut clicks": a held chord through every trick, slice, fade and gate, with a host whose clock is off - no edge anywhere */
    const auto edge = [](const Take &q) { fx::Biquad h[4]; for (int k = 0; k < 4; k++) h[k].hp(8000, k & 1 ? 1.31 : 0.54, 48000); double m = 0; size_t i = 0; for (float x : q.L) { for (auto &f : h) x = f(x); if (i++ > 24000) m = std::max(m, (double)std::fabs(x)); } return 20 * std::log10(m + 1e-9); };
    auto in2 = pad(48000, 8); for (size_t i = 0; i < 4800; i++) { const float g0 = (float)i / 4800; in2.L[i] *= g0 * g0; in2.R[i] *= g0 * g0; } const double lv = rms(in2.L); double worst = -200;
    for (int pr = 0; pr < 4; pr++) for (int tr = 0; tr < 4; tr++) for (int sl = 0; sl < 5; sl++) for (float gate : {0.4f, 1.0f}) for (float pitch : {0.0f, 1.0f, -5.0f}) {
        auto w = values(pr); w[CHANCE] = tr ? 1.0f : 0.6f; w[TRICK] = (float)tr; w[SLICE] = (float)sl; w[GATE] = gate; w[PITCH] = pitch; const double x = edge(run(w, in2, 48000, 512, nullptr, 123, 0.008)) - lv; worst = std::max(worst, x);
        CHECK(x < -45, "program %d, trick %d, slice %d, gate %.1f, pitch %.0f: a cut clicks (%.0f dB)", pr, tr, sl, (double)gate, (double)pitch, x); }
    std::printf("  the hardest cut of all settings: %.0f dB\n", worst);
    for (int pr = 0; pr < 4; pr++) restCheck(values(pr), fxSpec().presets[(size_t)pr].name);
    for (int tr = 1; tr < 4; tr++) { auto x = values(); x[CHANCE] = 1; x[TRICK] = (float)tr; restCheck(x, "every slice"); }
}
