/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * FM1 Sangeet built-in sample bank: synthesized tabla strokes and manjira.
 *
 * Modal synthesis, no recordings: each stroke is a sum of exponentially
 * decaying partials plus a short strike transient. The dayan (right drum)
 * uses the near-harmonic modes produced by its syahi (1:2:3:4:5); the
 * bayan (left drum) is lower and less harmonic, and GHE glides upward the
 * way a player's wrist raises its pitch. Dayan strokes are pitched at C4,
 * so pad TUNE 24 means Sa = C; each semitone of TUNE moves Sa by one key.
 *
 * Pads (MIDI notes): 0 GE 36, 1 NA 38, 2 TIN 37, 3 TUN 41, 4 TE 47,
 * 5 KE 48, 6 GHE 42, 7 MANJIRA 46. Dha = NA + GE, Dhin = TIN + GE. */
#ifndef FM1_DEMO_BANK_H
#define FM1_DEMO_BANK_H
#include <math.h>

static void demo_put32(uint8_t *p, uint32_t value)
{
    for (unsigned i = 0; i < 4; ++i) p[i] = (uint8_t)(value >> (8*i));
}
struct tabla_mode { double ratio, amp, t60; };
struct tabla_stroke {
    const char *name;
    double seconds, hz, glide, glide_time;   /* glide: final/initial pitch ratio. */
    double click, click_hz, thump, thump_t;  /* Strike noise and low body thump. */
    double level;
    struct tabla_mode mode[8];
};
static const struct tabla_stroke tabla_strokes[SAMPLE_DRUM_PADS] = {
    /* GE: open bayan, slight upward settle after the strike. */
    {"GE", 1.30, 98.0, 1.04, 0.06, 0.06, 900, 0.55, 0.030, 23500,
     {{1,1.00,1.05},{1.52,0.18,0.30},{2.03,0.22,0.45},{2.91,0.12,0.22},{3.97,0.06,0.14}}},
    /* NA: rim stroke, fundamental damped, bright ringing 2nd/3rd modes. */
    {"NA", 1.10, 261.63, 1.0, 0.0, 0.30, 4200, 0.08, 0.004, 21500,
     {{1,0.22,0.10},{2,1.00,0.95},{3,0.70,0.75},{4,0.42,0.55},{5,0.26,0.40},{6.08,0.10,0.18},{7.2,0.05,0.10}}},
    /* TIN: between syahi and rim, rounder, fundamental present. */
    {"TIN", 1.25, 261.63, 1.0, 0.0, 0.16, 3000, 0.10, 0.006, 21000,
     {{1,0.85,1.00},{2,0.62,0.80},{3,0.40,0.55},{4,0.20,0.38},{5,0.10,0.26}}},
    /* TUN: open centre stroke, long fundamental. */
    {"TUN", 1.70, 261.63, 0.995, 0.08, 0.10, 2200, 0.18, 0.008, 22000,
     {{1,1.00,1.60},{2,0.24,0.60},{3,0.12,0.35},{4,0.05,0.20}}},
    /* TE (TIT): flat fingers on the syahi, damped at once. */
    {"TE", 0.26, 261.63, 1.0, 0.0, 0.45, 2600, 0.50, 0.012, 19000,
     {{1,0.50,0.05},{1.59,0.40,0.04},{2.14,0.30,0.035},{2.65,0.22,0.03},{3.16,0.15,0.025}}},
    /* KE (KAT): flat hand on the bayan, closed thud. */
    {"KE", 0.22, 98.0, 1.0, 0.0, 0.35, 1400, 0.80, 0.020, 20000,
     {{1,0.70,0.06},{1.71,0.45,0.045},{2.63,0.30,0.035},{3.5,0.15,0.03}}},
    /* GHE: bayan meend, pitch rises about a fourth. */
    {"GHE", 1.60, 92.0, 1.40, 0.45, 0.05, 900, 0.50, 0.030, 23000,
     {{1,1.00,1.30},{2.03,0.20,0.50},{2.91,0.10,0.25},{3.97,0.05,0.15}}},
    /* MANJIRA: a pair of small cymbals; two slightly detuned partial sets. */
    {"MANJIRA", 2.20, 1460.0, 1.0, 0.0, 0.40, 9000, 0.0, 0.001, 16500,
     {{1,0.60,2.0},{1.637,0.50,1.8},{2.445,0.55,1.6},{3.301,0.40,1.3},{4.185,0.30,1.1},{5.062,0.22,0.9},{5.993,0.18,0.8},{6.986,0.12,0.6}}},
};
static const uint8_t *demo_bank(unsigned *bytes)
{
    static uint8_t *bank;
    static unsigned total;
    const double pi = 3.141592653589793, rate = 32000.0;
    if (!bank) {
        uint8_t *candidate = calloc(SAMPLE_DRUM_BANK_BYTES, 1);
        float *work = malloc(80000 * sizeof *work);
        int16_t *pcm = malloc(80000 * sizeof *pcm);
        unsigned offset = SAMPLE_DRUM_BANK_HEADER;
        uint32_t random = 0x2545f491u;
        if (!candidate || !work || !pcm) goto failed;
        for (unsigned pad = 0; pad < SAMPLE_DRUM_PADS; ++pad) {
            const struct tabla_stroke *s = &tabla_strokes[pad];
            const unsigned frames = (unsigned)(s->seconds * rate);
            if (frames > 80000) goto failed;
            double phase[8][2] = {{0}}, peak = 0;
            double noise_lp = 0, noise_hp = 0, thump_phase = 0;
            for (unsigned i = 0; i < frames; ++i) {
                const double t = i / rate;
                /* Pitch path: strike tension (slightly sharp) then optional glide. */
                double bend = 1 + 0.012 * exp(-t / 0.025);
                if (s->glide != 1.0) {
                    double u = s->glide_time > 0 ? fmin(1, t / s->glide_time) : 1;
                    u = u * u * (3 - 2 * u);
                    bend *= pow(s->glide, u);
                }
                double value = 0;
                for (unsigned m = 0; m < 8; ++m) {
                    const struct tabla_mode *mode = &s->mode[m];
                    if (mode->amp <= 0) continue;
                    double decay = exp(-6.907755 * t / mode->t60);
                    unsigned pairs = pad == 7 ? 2 : 1;   /* Manjira: two cymbals. */
                    for (unsigned c = 0; c < pairs; ++c) {
                        double hz = s->hz * mode->ratio * bend * (c ? 1.0127 : 1.0);
                        if (hz >= rate * 0.45) continue;
                        phase[m][c] += hz / rate;
                        phase[m][c] -= floor(phase[m][c]);
                        value += mode->amp * decay * sin(2 * pi * phase[m][c]) / pairs;
                    }
                }
                /* Strike: band-limited noise burst, then a low thump. */
                random = random * 1664525u + 1013904223u;
                double noise = (double)(random >> 8) / 8388608.0 - 1;
                double a = 1 - exp(-2 * pi * s->click_hz / rate);
                noise_lp += (noise - noise_lp) * a;
                double band = pad == 7 ? noise - noise_lp : noise_lp - noise_hp;
                noise_hp += (noise_lp - noise_hp) * (1 - exp(-2 * pi * 300.0 / rate));
                value += s->click * band * exp(-t / (pad == 7 ? 0.012 : 0.0025));
                if (s->thump > 0) {
                    thump_phase += s->hz * 0.5 * bend / rate;
                    value += s->thump * sin(2 * pi * thump_phase) * exp(-t / s->thump_t);
                }
                work[i] = (float)value;
                if (fabs(value) > peak) peak = fabs(value);
            }
            if (!(peak > 0)) goto failed;
            for (unsigned i = 0; i < frames; ++i) {
                double fade = fmin(1, fmin(i / 8.0, (frames - 1 - i) / 640.0));
                pcm[i] = (int16_t)(work[i] * fade * s->level / peak);
            }
            unsigned size = ((frames+SAMPLE_DRUM_CHUNK_FRAMES-1)/SAMPLE_DRUM_CHUNK_FRAMES)*SAMPLE_DRUM_CHUNK_BYTES;
            if (size > SAMPLE_DRUM_BANK_BYTES-offset) goto failed;
            uint8_t *encoded = fm1_sea_encode(pcm, frames, sample_dqt);
            if (!encoded) goto failed;
            uint8_t *entry = candidate+32+pad*28;
            demo_put32(entry,offset); demo_put32(entry+4,frames); demo_put32(entry+8,size);
            memcpy(entry+12,s->name,strlen(s->name));
            memcpy(candidate+offset,encoded,size); offset += size; free(encoded);
        }
        /* Existing 512-byte, 16-entry disk layout; the last eight are empty. */
        for (unsigned pad = SAMPLE_DRUM_PADS; pad < 16; ++pad) demo_put32(candidate+32+pad*28,offset);
        demo_put32(candidate,0x53314d46); demo_put32(candidate+4,1);
        demo_put32(candidate+8,offset); demo_put32(candidate+20,32000);
        uint32_t crc = UINT32_MAX;
        for (unsigned i = 0; i < offset; ++i) {
            crc ^= candidate[i];
            for (unsigned b = 0; b < 8; ++b) crc = (crc>>1) ^ (0xedb88320u & (0u-(crc&1)));
        }
        demo_put32(candidate+12,~crc);
        free(work); free(pcm); total = offset; bank = candidate;
        goto ready;
failed:
        free(work); free(pcm); free(candidate);
        if (bytes) *bytes = 0;
        return NULL;
    }
ready:
    if (bytes) *bytes = total;
    return bank;
}
#endif
