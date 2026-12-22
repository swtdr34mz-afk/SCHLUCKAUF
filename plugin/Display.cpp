/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHLUCKAUF) */
/* One bar in sixteen pieces. What stutters jumps up and down, what runs backwards is turned over, where the tape stops it sinks. */
#include "FxCanvas.h"
using juce::Colour;

namespace
{
struct Pic : FxDisplay {
    float pk[16] = {}, jump[16] = {}, sh[16][22], pos = 0, shown = -1; int kind[16] = {}, last = -1, still = 0; bool play = false; juce::Random r{5};
    Pic() { for (auto &c : sh) for (int j = 0; j < 22; j++) c[j] = (0.25f + 0.75f * r.nextFloat()) * (1 - 0.6f * (float)j / 22); }
    bool advance(const fx::View &v) override
    {
        pos = v.meter(32); const int now = juce::jlimit(0, 15, (int)pos); float s = 0; play = false;
        for (int i = 0; i < 16; i++) { const float w = juce::jlimit(0.0f, 1.0f, (fx::lin2db(v.meter(i)) + 40) / 38); pk[i] += (w - pk[i]) * 0.5f; kind[i] = (int)v.meter(i + 16); jump[i] *= 0.90f; s += pk[i] * (float)(i + 2) + (float)kind[i] * (float)(i + 1) + jump[i]; play = play || pk[i] > 0.02f; }
        if (now != last) { last = now; if (play) for (float &x : sh[now]) x = 0.6f * x + 0.4f * r.nextFloat(); if (kind[now]) jump[now] = r.nextBool() ? 1.0f : -1.0f; } if (kind[now] == 1 && r.nextFloat() < 0.25f) jump[now] = r.nextBool() ? 1.0f : -1.0f;
        s += play ? pos * 3 : 0; still = std::abs(s - shown) < 0.004f ? still + 1 : 0; shown = s; return still < 3;
    }
    void draw(const fx::View &, const fx::Layer &layer) override
    {
        layer([](fx::Canvas &c) { c.rect(0, 0, c.A, 100, Colour(0xff050306)); }, 0);
        const auto cell = [&](fx::Canvas &c, int i, float dx, Colour col, float al) {
            const float w = (c.A - 14) / 16, x = 7 + w * (float)i + dx, k = (float)kind[i], y = 50 + (kind[i] == 1 ? 9 * jump[i] : kind[i] == 3 ? 7.0f : 0.0f); c.g.setColour(col.withAlpha((kind[i] ? 0.20f : 0.07f) * al)); c.g.fillRoundedRectangle(x + 0.6f, y - 27, w - 1.2f, 54, 1.2f);
            for (int j = 0; j < 22; j++) { const int q = k == 2 ? 21 - j : k == 3 ? j / 3 : j; const float h = 0.5f + 25 * pk[i] * sh[i][q] * (k == 3 ? 1 - 0.6f * (float)j / 22 : 1.0f); c.rect(x + 1.3f + (w - 2.9f) * (float)j / 21, y - h, 0.45f, 2 * h, col.withAlpha((kind[i] ? 1.0f : 0.55f) * al)); } };
        layer([&](fx::Canvas &c) { for (int i = 0; i < 16; i++) if (!kind[i]) cell(c, i, 0, c.a, 1); }, 0.3f);
        layer([&](fx::Canvas &c) { for (int i = 0; i < 16; i++) if (kind[i]) cell(c, i, -1.6f * jump[i], c.a, 0.35f); }, 0);
        layer([&](fx::Canvas &c) { for (int i = 0; i < 16; i++) if (kind[i]) cell(c, i, 0, c.hi, 1); }, 0.75f);
        layer([&](fx::Canvas &c) { const float w = (c.A - 14) / 16; for (int i = 0; i <= 16; i++) c.line(7 + w * (float)i, 10, 7 + w * (float)i, i % 4 ? 14.0f : 17.0f, 0.4f, c.a.withAlpha(0.6f)); const char *nm[] = {"", "STUTTER", "REV", "TAPE STOP"};
            for (int i = 0; i < 16;) { int j = i; while (j < 16 && kind[j] == kind[i]) j++; if (kind[i]) { const float x0 = 7 + w * (float)i + 1, x1 = 7 + w * (float)j - 1; c.line(x0, 87, x1, 87, 1.0f, c.hi); const bool room = j - i > 1; c.text(room || kind[i] == 2 ? nm[kind[i]] : kind[i] == 1 ? "STU" : "STOP", (x0 + x1) / 2, 95.8f, 6.4f, c.hi, 0.5f); } i = j; } }, 0.45f);
        layer([&](fx::Canvas &c) { if (play) { const float x = 7 + (c.A - 14) * pos / 16; c.line(x, 9, x, 89, 0.7f, juce::Colours::white); } }, 1.0f);
    }
};
} // namespace
std::unique_ptr<FxDisplay> fxMakeDisplay() { return std::make_unique<Pic>(); }
