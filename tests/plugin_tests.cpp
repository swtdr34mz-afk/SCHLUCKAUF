#include "fxtest.h"
static double clicks(const Buf &b, size_t from = 4800) { fx::Biquad h1, h2; h1.hp(6000, 0.7, 48000); h2.hp(6000, 0.7, 48000); double m = 0; for (size_t i = 0; i < b.size(); i++) { const float y = h2(h1(b[i])); if (i > from) m = std::max(m, (double)std::fabs(y)); } return m; }
enum { SLICE, REPEATS, PITCH, GATE, CHANCE, FADE, TRICK, MIX };
void pluginTests()
{
    auto v = values(); v[CHANCE] = 0; auto in = drums(48000, 3), o = run(v, in, 48000); double d = 0; for (size_t i = 0; i < in.L.size(); i++) d = std::max(d, (double)std::fabs(o.L[i] - in.L[i])); CHECK(d < 1e-6, "CHANCE 0 changes something");
    /* STUTTER: the second slice is the first again */
    v[CHANCE] = 1; v[TRICK] = 1; v[REPEATS] = 3; v[GATE] = 1; Take t; std::mt19937 g(4); std::uniform_real_distribution<float> u(-0.3f, 0.3f); float l = 0; for (int i = 0; i < 48000 * 3; i++) { l += 0.2f * (u(g) - l); t.L.push_back(l); } t.R = t.L; o = run(v, t, 48000);
    double e = 0, s = 0; for (int k = 1; k <= 3; k++) for (int i = 400; i < 5600; i++) { const double x = o.L[(size_t)(k * 6000 + i)] - t.L[(size_t)i]; e += x * x; s += t.L[(size_t)i] * t.L[(size_t)i]; } std::printf("  STUTTER: repeats differ from the slice by %.0f dB\n", 10 * std::log10(e / s + 1e-12)); CHECK(e < 0.001 * s, "STUTTER does not repeat");
    v[TRICK] = 2; o = run(v, t, 48000); e = s = 0; for (int i = 400; i < 5600; i++) { const double x = o.L[(size_t)(12000 + i)] - t.L[(size_t)(12000 - 1 - i)]; e += x * x; s += o.L[(size_t)(12000 + i)] * o.L[(size_t)(12000 + i)]; } CHECK(e < 0.001 * s, "REVERSE does not run backwards (%.2f)", e / s);
    v[TRICK] = 3; v[REPEATS] = 8; o = run(v, sine(48000, 3, 1000, -6), 48000); int z1 = 0, z2 = 0; for (int i = 48000; i < 50000; i++) { z1 += o.L[(size_t)i] < 0 && o.L[(size_t)i + 1] >= 0; z2 += o.L[(size_t)i + 30000] < 0 && o.L[(size_t)i + 30001] >= 0; } std::printf("  TAPE STOP: %d waves at the start, %d later\n", z1, z2); CHECK(z2 < z1 * 0.6, "the tape does not slow down");
    for (int k = 1; k < 4; k++) { v = values(); v[CHANCE] = 1; v[TRICK] = (float)k; o = run(v, sine(48000, 6, 220, -6), 48000); std::printf("  trick %d: clicks %.4f\n", k, clicks(o.L)); CHECK(clicks(o.L) < 0.03, "trick %d clicks (%.3f)", k, clicks(o.L)); }
}
