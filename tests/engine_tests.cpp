#include <clocale>
/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (NIQUE D0) */
/* The engine's tests, without JUCE: every program at three rates, any buffer size the same, every parameter swept,
 * every waveform in every configuration, every filter, the arpeggiator, hold, the morphs, MUTATE and RANDOMIZE.
 *   cmake -S tests -B build-tests && cmake --build build-tests && build-tests/engine_tests [--wav dir] */
#include <algorithm>
#include "nique.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace nq;

namespace nq
{
int presetProblems(char *msg, int n);
}

static int failures = 0;
#define CHECK(c, ...)                                                                                                 \
    do {                                                                                                              \
        if (!(c)) {                                                                                                   \
            failures++;                                                                                               \
            std::printf("FAIL %s:%d  ", __FILE__, __LINE__);                                                          \
            std::printf(__VA_ARGS__);                                                                                 \
            std::printf("\n");                                                                                        \
        }                                                                                                             \
    } while (0)

struct Stats {
    float peak = 0.0f, rms = 0.0f;
    bool finite = true;
};

static Stats run(Engine &e, int frames, int blockSize, std::vector<float> *keepL = nullptr, std::vector<float> *keepR = nullptr)
{
    Stats s;
    std::vector<float> l((size_t)blockSize), r((size_t)blockSize);
    double sum = 0.0;
    int done = 0;
    while (done < frames) {
        int n = std::min(blockSize, frames - done);
        e.render(l.data(), r.data(), n);
        for (int i = 0; i < n; i++) {
            if (!std::isfinite(l[(size_t)i]) || !std::isfinite(r[(size_t)i]))
                s.finite = false;
            s.peak = std::max(s.peak, std::max(std::fabs(l[(size_t)i]), std::fabs(r[(size_t)i])));
            sum += (double)l[(size_t)i] * l[(size_t)i] + (double)r[(size_t)i] * r[(size_t)i];
            if (keepL) {
                keepL->push_back(l[(size_t)i]);
                keepR->push_back(r[(size_t)i]);
            }
        }
        done += n;
    }
    s.rms = (float)std::sqrt(sum / (2.0 * frames));
    return s;
}

static void load(Engine &e, const float *v)
{
    for (int i = 0; i < NPARAMS; i++)
        e.set(i, v[i]);
}

static void writeWav(const std::string &path, const std::vector<float> &l, const std::vector<float> &r, int sr)
{
    FILE *f = std::fopen(path.c_str(), "wb");
    if (!f)
        return;
    uint32_t n = (uint32_t)l.size(), bytes = n * 4;
    auto w32 = [f](uint32_t x) { std::fwrite(&x, 4, 1, f); };
    auto w16 = [f](uint16_t x) { std::fwrite(&x, 2, 1, f); };
    std::fwrite("RIFF", 1, 4, f);
    w32(36 + bytes);
    std::fwrite("WAVEfmt ", 1, 8, f);
    w32(16);
    w16(1);
    w16(2);
    w32((uint32_t)sr);
    w32((uint32_t)sr * 4);
    w16(4);
    w16(16);
    std::fwrite("data", 1, 4, f);
    w32(bytes);
    for (uint32_t i = 0; i < n; i++) {
        int16_t a = (int16_t)std::lround(std::max(-1.0f, std::min(1.0f, l[i])) * 32767.0f);
        int16_t b = (int16_t)std::lround(std::max(-1.0f, std::min(1.0f, r[i])) * 32767.0f);
        std::fwrite(&a, 2, 1, f);
        std::fwrite(&b, 2, 1, f);
    }
    std::fclose(f);
}

/* a phrase: a chord, then a melody, then release */
static Stats phrase(Engine &e, int sr, int blockSize, std::vector<float> *kl = nullptr, std::vector<float> *kr = nullptr)
{
    Stats all;
    auto acc = [&all](Stats s) {
        all.peak = std::max(all.peak, s.peak);
        all.rms = std::max(all.rms, s.rms);
        all.finite = all.finite && s.finite;
    };
    e.tempo(120.0);
    e.position(0.0, false);
    e.noteOn(48, 0.9f);
    e.noteOn(55, 0.7f);
    e.noteOn(64, 0.8f);
    acc(run(e, sr / 2, blockSize, kl, kr));
    e.modWheel(1.0f);
    acc(run(e, sr / 4, blockSize, kl, kr));
    e.noteOff(48);
    e.noteOff(55);
    e.noteOff(64);
    e.modWheel(0.0f);
    const int mel[6] = {60, 67, 72, 71, 67, 62};
    for (int k = 0; k < 6; k++) {
        e.noteOn(mel[k], 0.4f + 0.1f * (float)k);
        acc(run(e, sr / 8, blockSize, kl, kr));
        e.noteOff(mel[k]);
    }
    acc(run(e, sr, blockSize, kl, kr));
    return all;
}

int main(int argc, char **argv)
{
    CHECK(nq::numPresets() == 4 && std::strcmp(nq::presetName(0), "INIT PATCH") == 0, "factory: INIT + 3 SIGNATURE");
    std::string wavDir;
    for (int i = 1; i + 1 < argc; i++)
        if (std::strcmp(argv[i], "--wav") == 0)
            wavDir = argv[i + 1];

    /* the table */
    char msg[200] = {};
    CHECK(presetProblems(msg, sizeof msg) == 0, "a program's setting is unknown: %s", msg);
    for (int i = 0; i < NPARAMS; i++) {
        CHECK(paramIndex(PARAMS[i].id) == i, "id %s", PARAMS[i].id);
        CHECK(PARAMS[i].def >= 0.0f && PARAMS[i].def <= paramMax(i), "default of %s", PARAMS[i].id);
        char t[64];
        paramText(i, PARAMS[i].def, t, sizeof t);
        CHECK(t[0] != 0, "text of %s", PARAMS[i].id);
    }
    for (int m = 0; m < NMORPH; m++)
        CHECK(morphOf(MORPHS[m].target) == m, "morph %d", m);

    std::vector<float> v((size_t)NPARAMS);

    /* the programs read the same under a language with a comma for decimals (Polish, German ...) */
    {
        std::vector<float> c((size_t)NPARAMS);
        const char *comma[] = {"pl_PL.UTF-8", "de_DE.UTF-8", "fr_FR.UTF-8"};
        for (const char *loc : comma)
            if (std::setlocale(LC_ALL, loc)) {
                for (int k = 0; k < numLegacy(); k++) {
                    std::setlocale(LC_ALL, "C");
                    legacyValues(k, c.data());
                    std::setlocale(LC_ALL, loc);
                    legacyValues(k, v.data());
                    CHECK(c == v, "program %d reads differently under %s", k, loc);
                }
                std::printf("programs checked under %s\n", loc);
                break;
            }
        std::setlocale(LC_ALL, "C");
    }

    /* every program, three rates */
    std::printf("%-18s %8s %8s\n", "program", "peak", "rms");
    for (int sr : {44100, 48000, 96000}) {
        for (int k = 0; k < numLegacy(); k++) {
            Engine e;
            e.prepare(sr);
            legacyValues(k, v.data());
            load(e, v.data());
            std::vector<float> kl, kr;
            bool keep = !wavDir.empty() && sr == 48000;
            Stats s = phrase(e, sr, 512, keep ? &kl : nullptr, keep ? &kr : nullptr);
            CHECK(s.finite, "%s at %d: not finite", legacyName(k), sr);
            CHECK(s.peak < 1.6f, "%s at %d: too loud (%.2f)", legacyName(k), sr, s.peak);
            CHECK(s.peak > 0.02f, "%s at %d: silent (%.4f)", legacyName(k), sr, s.peak);
            if (sr == 48000)
                std::printf("%-18s %8.3f %8.3f\n", legacyName(k), s.peak, s.rms);
            if (keep) {
                std::string name = legacyName(k);
                for (char &c : name)
                    if (c == ' ' || c == '/')
                        c = '_';
                writeWav(wavDir + "/" + std::to_string(k) + "_" + name + ".wav", kl, kr, sr);
            }
        }
    }

    /* any buffer size: the same samples */
    {
        legacyValues(2, v.data());
        std::vector<float> a, b, al, bl;
        for (int bs : {512, 37}) {
            Engine e;
            e.prepare(48000);
            load(e, v.data());
            phrase(e, 48000, bs, bs == 512 ? &a : &b, bs == 512 ? &al : &bl);
        }
        float diff = 0.0f;
        for (size_t i = 0; i < a.size() && i < b.size(); i++)
            diff = std::max(diff, std::fabs(a[i] - b[i]));
        CHECK(a.size() == b.size() && diff < 1e-6f, "buffer sizes differ: %g", diff);
    }

    /* every waveform in every configuration, every filter */
    {
        int bad = 0;
        for (int w = 0; w < 47; w++)
            for (int c = 0; c < PARAMS[OSC_CONFIG].nChoices; c++) {
                Engine e;
                e.prepare(44100);
                initSound(v.data());
                v[OSC_WAVE] = (float)w;
                v[OSC_CONFIG] = (float)c;
                v[OSC_CTRL] = (float)((w * 7 + c * 3) % 10) / 9.0f;
                v[OSC_MENV] = 0.5f;
                v[OSC_LFO] = 0.4f;
                v[FLT_TYPE] = (float)((w + c) % 6);
                v[FLT_RES] = 0.9f;
                v[FLT_FREQ] = 0.55f;
                load(e, v.data());
                e.noteOn(36 + (w + c) % 60, 1.0f);
                Stats s = run(e, 6000, 256);
                if (!s.finite || s.peak > 2.0f || s.peak < 1e-4f) {
                    if (bad < 6)
                        std::printf("  wave %d config %d filter %d: peak %.4f finite %d\n", w, c, (w + c) % 6, s.peak,
                                    (int)s.finite);
                    bad++;
                }
            }
        CHECK(bad == 0, "%d waveform/configuration pairs misbehave", bad);
    }

    /* every parameter swept, everything on, under notes */
    {
        Engine e;
        e.prepare(48000);
        legacyValues(3, v.data());
        v[FX_ON] = v[DLY_ON] = v[REV_ON] = 1.0f;
        load(e, v.data());
        for (int n : {40, 52, 59, 64, 71})
            e.noteOn(n, 0.8f);
        bool fin = true;
        float peak = 0.0f;
        for (int i = 0; i < NPARAMS; i++)
            for (int s = 0; s <= 4; s++) {
                e.set(i, paramMax(i) * (float)s / 4.0f);
                Stats st = run(e, 600, 128);
                fin = fin && st.finite;
                peak = std::max(peak, st.peak);
            }
        CHECK(fin, "a sweep went non-finite");
        CHECK(peak < 6.0f, "a sweep got too loud: %.2f", peak);
    }

    /* the arpeggiator: free and with the host's clock */
    {
        Engine e;
        e.prepare(48000);
        legacyValues(0, v.data());
        v[ARP_RUN] = 1.0f;
        v[ARP_SYNC] = 0.0f;
        v[AENV_R] = 0.0f;
        load(e, v.data());
        e.noteOn(60, 0.8f);
        e.noteOn(64, 0.8f);
        Stats s = run(e, 48000, 512);
        CHECK(s.finite && s.peak > 0.05f, "arp free: peak %.3f", s.peak);
        e.set(ARP_SYNC, 1.0f);
        double ppq = 0.0;
        for (int b = 0; b < 100; b++) {
            e.position(ppq, true);
            run(e, 480, 480);
            ppq += 480.0 * 2.0 / 48000.0;
        }
        e.noteOff(60);
        e.noteOff(64);
        run(e, 24000, 512);
        CHECK(e.voicesSounding() == 0, "arp: voices left: %d", e.voicesSounding());
    }

    /* HOLD keeps the notes; turning it off lets them go */
    {
        Engine e;
        e.prepare(48000);
        initSound(v.data());
        v[HOLD] = 1.0f;
        v[AENV_R] = 0.0f;
        load(e, v.data());
        e.noteOn(60, 0.8f);
        e.noteOff(60);
        run(e, 4800, 256);
        CHECK(e.voicesSounding() == 1, "hold: %d voices", e.voicesSounding());
        e.set(HOLD, 0.0f);
        run(e, 9600, 256);
        CHECK(e.voicesSounding() == 0, "hold off: %d voices", e.voicesSounding());
    }

    /* unison: 4 voices a note; mono: 1 */
    {
        Engine e;
        e.prepare(48000);
        initSound(v.data());
        v[UNISON] = 2.0f;
        load(e, v.data());
        e.noteOn(60, 0.8f);
        e.noteOn(64, 0.8f);
        run(e, 960, 64);
        CHECK(e.voicesSounding() == 8, "unison 2: %d voices", e.voicesSounding());
        e.allNotesOff();
        e.set(UNISON, 0.0f);
        e.set(VOICE_MODE, 1.0f);
        run(e, 48000, 512);
        e.noteOn(60, 0.8f);
        e.noteOn(64, 0.8f);
        run(e, 960, 64);
        CHECK(e.voicesSounding() == 1, "mono: %d voices", e.voicesSounding());
    }

    /* the morph: the wheel opens the filter */
    {
        float rms[2];
        for (int w = 0; w < 2; w++) {
            Engine e;
            e.prepare(48000);
            initSound(v.data());
            v[FLT_FREQ] = 0.3f;
            v[MW_FLT_FREQ] = 1.0f;
            load(e, v.data());
            e.modWheel(w ? 1.0f : 0.0f);
            e.noteOn(48, 0.8f);
            run(e, 4800, 256);
            std::vector<float> l, r;
            run(e, 4800, 256, &l, &r);
            double hi = 0.0;                  /* the brightness: the first difference's energy */
            for (size_t i = 1; i < l.size(); i++)
                hi += (double)(l[i] - l[i - 1]) * (l[i] - l[i - 1]);
            rms[w] = (float)hi;
        }
        CHECK(rms[1] > rms[0] * 4.0f, "the wheel's morph: %.4f -> %.4f", rms[0], rms[1]);
    }

    /* MUTATE and RANDOMIZE: in range, still sounding */
    {
        int silent = 0;
        for (uint32_t seed = 1; seed <= 60; seed++) {
            legacyValues((int)(seed % (uint32_t)numLegacy()), v.data());
            v[ARP_RUN] = 0.0f;
            if (seed % 2)
                mutate(v.data(), seed, MS_NONE);
            else
                randomize(v.data(), seed, MS_NONE);
            if (seed % 5 == 0)
                mutate(v.data(), seed, MS_WHEEL);
            if (seed % 7 == 0)
                randomize(v.data(), seed, MS_VEL);
            for (int i = 0; i < NPARAMS; i++)
                CHECK(v[(size_t)i] >= 0.0f && v[(size_t)i] <= paramMax(i), "seed %u: %s = %f", seed, PARAMS[i].id,
                      v[(size_t)i]);
            Engine e;
            e.prepare(44100);
            load(e, v.data());
            e.noteOn(57, 0.9f);
            Stats s = run(e, 22050, 512);
            CHECK(s.finite, "seed %u: not finite", seed);
            if (s.peak < 0.005f)
                silent++;
        }
        CHECK(silent <= 3, "%d of 60 mutations are silent", silent);
    }

    /* the amp envelope's RELEASE all the way up: the note still sounds a second after the key (a release cut short
       was a bug in SUPER GEMEIN - this keeps it from coming back) */
    {
        Engine e;
        e.prepare(44100.0);
        e.set(AENV_D, 1.0f);                             /* (DECAY at max: the A1's sustain) */
        e.set(AENV_R, 1.0f);
        run(e, 4410, 256);
        e.noteOn(60, 0.8f);
        run(e, 22050, 256);
        e.noteOff(60);
        run(e, 44100, 256);                              /* one second after the key */
        Stats a = run(e, 4410, 256);
        std::printf("  release max: rms %.4f a second after the key\n", a.rms);
        CHECK(a.rms > 0.001, "amp RELEASE at max: silent a second after the key (%.5f)", a.rms);
    }

    if (failures == 0)
        std::printf("all good\n");
    /* a patch change while keys are held: letting go ends every note (a bug SCH1T had - Phillix, Discord). Compared
       with the same keys on the new patch alone, so a patch that rings on by design does not count */
    {
        Engine e;
        e.prepare(48000.0);
        std::vector<float> bl(256), br(256), pv(NPARAMS);
        auto go = [&](int n) { for (int d = 0; d < n; d += 256) e.render(bl.data(), br.data(), std::min(256, n - d)); };
        const int N = numLegacy();
        for (int k = 0; k < N; k++) {
            e.panic(); go(256);
            legacyValues(k, pv.data()); load(e, pv.data());
            e.noteOn(60, 0.8f); e.noteOn(64, 0.8f);
            go(4800);
            legacyValues((k + 1) % N, pv.data()); load(e, pv.data());
            go(2400);
            e.noteOff(60); e.noteOff(64);
            go(48000 * 12);
            int a = e.voicesSounding();
            e.panic(); go(256);
            legacyValues((k + 1) % N, pv.data()); load(e, pv.data());
            e.noteOn(60, 0.8f); e.noteOn(64, 0.8f);
            go(7200);
            e.noteOff(60); e.noteOff(64);
            go(48000 * 12);
            int b = e.voicesSounding();
            CHECK(a <= b, "patch %d -> %d while keys are held: %d voices still sound (%d without the change)", k, (k + 1) % N, a, b);
        }
    }
    /* crackle and NaN check (as pluginval does): every parameter at random, programs and automation; a NaN fails */
    {
        uint32_t seed = 0x1234567u;
        auto rnd01 = [&seed]() { seed = seed * 1664525u + 1013904223u; return (float)(seed >> 8) / 16777216.0f; };
        auto rv = [&](int k) { float m = paramMax(k); return PARAMS[k].nChoices > 0 ? (float)(int)(rnd01() * (m + 0.999f)) : rnd01() * m; };
        int nanAt = -1;
        std::vector<float> L(64), R(64), pv(NPARAMS);
        for (int it = 0; it < 120; it++) {
            Engine e;
            e.prepare(48000.0);
            legacyValues(it % numLegacy(), pv.data());
            if (it >= 30)
                for (int k = 0; k < NPARAMS; k++) pv[(size_t)k] = rv(k);
            load(e, pv.data());
            e.noteOn(48, 0.9f); e.noteOn(55, 0.9f); e.noteOn(60, 0.9f); e.noteOn(64, 0.9f);
            for (int b = 0; b < 48000 / 64; b++) {
                if (b > 100 && (b % 4) == 0) { int k = (int)(rnd01() * NPARAMS) % NPARAMS; e.set(k, rv(k)); }
                e.render(L.data(), R.data(), 64);
                for (int i = 0; i < 64; i++)
                    if ((!std::isfinite(L[i]) || !std::isfinite(R[i])) && nanAt < 0) nanAt = it;
            }
        }
        CHECK(nanAt < 0, "fuzz: NaN or infinity (run %d)", nanAt);
    }
    /* clicks: a switch while a chord sounds (a wave, the effects in and out, a cutoff jump). Measured as the hiss of
       the change (the 2nd difference's energy in 1.3 ms windows) in its first 15 ms against the sound's usual (the
       brighter of before and after, or a quarter of its loudest burst before) - a click stands out */
    {
        struct Ev { const char *what; int p; float from, to; };
        const Ev evs[] = {
            {"FILTER DRIVE", FLT_DRIVE, 0.0f, 1.0f},
            {"WAVE", OSC_WAVE, 0.0f, 2.0f}, {"FX ON", FX_ON, 0.0f, 1.0f}, {"FX OFF", FX_ON, 1.0f, 0.0f},
                          {"FX TYPE", FX_TYPE, 0.0f, 2.0f}, {"DELAY ON", DLY_ON, 0.0f, 1.0f}, {"DELAY OFF", DLY_ON, 1.0f, 0.0f},
                          {"REVERB ON", REV_ON, 0.0f, 1.0f}, {"REVERB OFF", REV_ON, 1.0f, 0.0f}, {"CUTOFF jump", FLT_FREQ, 1.0f, 0.5f}};
        float worst = 0.0f;
        const char *worstWhat = "";
        for (const auto &ev : evs) {
            Engine e;
            e.prepare(48000.0);
            std::vector<float> pv(NPARAMS);
            legacyValues(0, pv.data());
            if (ev.p == FX_TYPE) pv[FX_ON] = 1.0f;
            pv[(size_t)ev.p] = ev.from;
            load(e, pv.data());
            e.noteOn(48, 0.9f); e.noteOn(55, 0.9f); e.noteOn(60, 0.9f);
            std::vector<float> L(48000), R(48000);
            const int W = 64;
            auto hf = [&](int w) { double s = 0; for (int i = w * W + 2; i < (w + 1) * W; i++) { float a = L[i] - 2 * L[i - 1] + L[i - 2], b = R[i] - 2 * R[i - 1] + R[i - 2]; s += a * a + b * b; } return s; };
            e.render(L.data(), R.data(), 24000);
            e.render(L.data(), R.data(), 1777);
            std::vector<double> before;
            for (int w = 0; w < 1777 / W; w++) before.push_back(hf(w));
            double bmax = *std::max_element(before.begin(), before.end());
            std::nth_element(before.begin(), before.begin() + before.size() / 2, before.end());
            e.set(ev.p, ev.to);
            e.render(L.data(), R.data(), 4800);
            double burst = 0;
            for (int w = 0; w < 720 / W + 1; w++) burst = std::max(burst, hf(w));
            std::vector<double> later;
            for (int w = 1440 / W; w < 3840 / W; w++) later.push_back(hf(w));
            double lmax = *std::max_element(later.begin(), later.end());
            std::nth_element(later.begin(), later.begin() + later.size() / 2, later.end());
            double usual = std::max({later[later.size() / 2], before[before.size() / 2], bmax / 4, lmax / 4}) + 1e-9;
            float ratio = (float)(burst / usual);
            std::printf("  click %-12s %.1f x\n", ev.what, ratio);
            if (ratio > worst) { worst = ratio; worstWhat = ev.what; }
        }
        std::printf("  clicks: worst %s %.1f x the sound's usual hiss\n", worstWhat, worst);
        CHECK(worst < 20.0f, "a click: %s, %.1f x the sound's usual hiss", worstWhat, worst);
    }
    /* MPE: a note's own bend and slide (on its channel) move that note only; another channel leaves it alone; with
       MPE off a bend on any channel moves every note, as before */
    {
        auto render = [&](bool mpe, int bendCh, int slideCh) {
            Engine e;
            e.prepare(48000.0); { std::vector<float> pv(NPARAMS); legacyValues(0, pv.data()); load(e, pv.data()); }
            e.setMpe(mpe);
            e.noteChannel(3);
            e.noteOn(60, 0.8f);
            e.noteChannel(0);
            if (bendCh) e.mpeBend(bendCh, 0.5f);
            if (slideCh) e.mpeSlide(slideCh, 1.0f);
            std::vector<float> L(24000), R(24000);
            for (int i = 0; i < 24000; i += 256) e.render(L.data() + i, R.data() + i, std::min(256, 24000 - i));
            return L;
        };
        auto diff = [](const std::vector<float> &a, const std::vector<float> &b) {
            double d = 0;
            for (size_t i = 0; i < a.size(); i++) d += std::fabs((double)a[i] - b[i]);
            return d;
        };
        auto plain = render(true, 0, 0);
        double other = diff(plain, render(true, 2, 0)) + diff(plain, render(true, 0, 2));
        double own = diff(plain, render(true, 3, 0)), slide = diff(plain, render(true, 0, 3));
        double off = diff(render(false, 0, 0), render(false, 2, 0));
        std::printf("  MPE: own bend %.2f, own slide %.2f, other channel %.6f, MPE off %.2f\n", own, slide, other, off);
        CHECK(other < 1e-6, "MPE: bend/slide on another channel moved the note (%.6f)", other);
        CHECK(own > 1.0, "MPE: the note's own bend did nothing (%.3f)", own);
        CHECK(slide > 0.1, "MPE: the note's own slide did nothing (%.3f)", slide);
        CHECK(off > 1.0, "MPE off: a bend should move every note (%.3f)", off);
    }
    {   /* VOICE LIMIT: turned down while they sound, the voices above it go; then never more than that, and never silence */
        Engine e;
        e.prepare(48000);
        float v[NPARAMS];
        initSound(v);
        v[AENV_R] = 0.1f;
        load(e, v);
        std::vector<float> l(512), r(512);
        auto go = [&](float sec) {
            double e2 = 0;
            const int n = (int)(sec * 48000.0f / 512.0f);
            for (int i = 0; i < n; i++) {
                e.render(l.data(), r.data(), 512);
                for (float x : l) e2 += std::isfinite(x) ? (double)x * x : 1e9;
            }
            return (float)std::sqrt(e2 / std::max(1, n * 512));
        };
        for (int k = 0; k < NVOICES; k++) e.noteOn(24 + k, 0.8f);
        go(0.3f);
        const int all = e.voicesSounding();
        e.setVoiceLimit(3);
        go(4.0f);
        const int few = e.voicesSounding();
        std::printf("  voice limit: %d voices, 3 with the limit at 3: %d\n", all, few);
        CHECK(all > 3 && few >= 1 && few <= 3, "voice limit 3 while NVOICES keys sound");
        for (int k = 0; k < NVOICES; k++) e.noteOff(24 + k);
        for (int cap = 1; cap <= 5; cap++) {
            e.setVoiceLimit(cap);
            for (int k = 0; k < 9; k++) {
                e.noteOn(40 + k * 3, 0.8f);
                go(0.05f);
                if (k & 1) e.noteOff(40 + k * 3);
            }
            go(1.0f);
            const int most = e.voicesSounding();
            const float lvl = go(0.2f);
            CHECK(most <= std::max(cap, 1), "voice limit: more voices than it allows");
            CHECK(lvl > 0.0005f && lvl < 2.0f, "voice limit: no sound");
            for (int k = 0; k < 9; k++) e.noteOff(40 + k * 3);
        }
        go(3.0f);
        e.setVoiceLimit(NVOICES);
        for (int k = 0; k < NVOICES; k++) e.noteOn(24 + k, 0.8f);
        go(0.3f);
        CHECK(e.voicesSounding() == all, "voice limit off again: all the voices are back");
    }
    return failures == 0 ? 0 : 1;
}
