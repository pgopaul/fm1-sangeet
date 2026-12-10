/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * FM1 Sangeet factory projects: sixteen taals and styles.
 *
 * Each project is a small text recipe expanded into the normal editable
 * project format at load time (no 4 KiB images in program Flash):
 *  - theka: tabla bols per matra on the SAMPLER track (built-in tabla bank);
 *  - lehra/melody/bass: sargam per matra on DX7 tracks;
 *  - tanpura: Pa Sa Sa Sa(kharaj) plucks spread over the cycle;
 *  - folk drums and claps: one character per step.
 * Grouping "(a b)" divides one matra; "-" holds the previous swara; "." rests.
 * The sequencer loops at 16/32/48/64 steps, so taals whose matras fit that
 * grid (6, 8, 12, 16) are used; Rupak and Jhaptaal need a future taal player. */
#include "instrument.h"
#include "fm_patch.h"
#include "drum808.h"
#include "sampledrum.h"
#include "sangeet_voices.h"
#include <string.h>

/* Sampler pads in the built-in tabla bank. */
enum { P_GE, P_NA, P_TIN, P_TUN, P_TE, P_KE, P_GHE, P_JH };
#define B(p) (1U << (p))
/* Bols are written one letter each: D dha, d dhin/dhi/din, N na/ta, t tin/di,
 * U tun/tu, T te/ti/ra/tit, K ke/ka/ki/kat, G ge/ga, h ghe (bayan meend),
 * J manjira. "+" plays two together (D+J = dha with manjira); "-" is a rest. */
static const char bol_codes[] = "DdNtUTKGhJ";
static const uint8_t bol_masks[] = {B(P_NA)|B(P_GE), B(P_TIN)|B(P_GE), B(P_NA), B(P_TIN), B(P_TUN),
    B(P_TE), B(P_KE), B(P_GE), B(P_GHE), B(P_JH)};
#undef B

enum part_kind { TABLA, TANPURA, MELODY, BASS, DRUMS, CLAPS, CHORDS };
struct part {
    uint8_t kind, program, level, sends; /* sends: reverb + 16 * delay (0..15 each). */
    const char *text;                    /* NULL for TANPURA. */
};
struct project {
    char name[13];
    uint8_t raga;                        /* Index in raga.c's table. */
    uint8_t bpm, spm, matras, swing, shruti, chord;
    uint8_t reverb, feedback, fx_level;
    struct part part[5];
};
#define T(level, text) {TABLA, 0, level, 3, text}
#define TP(prog, level) {TANPURA, prog, level, 4, NULL}
#define M(prog, level, rev, dly, text) {MELODY, prog, level, (rev) + 16 * (dly), text}
#define BS(prog, level, text) {BASS, prog, level, 0, text}
#define DR(prog, level, text) {DRUMS, prog, level, 2, text}
#define CL(level, text) {CLAPS, 0, level, 3, text}
#define CH(prog, level, text) {CHORDS, prog, level, 4, text}

static const struct project projects[GROOVE_FACTORY_PROJECTS] = {
    {"TEENTAAL", 1 /* YAMAN */, 100, 4, 16, 0, 1, 0, 78, 30, 78, {
        T(100, "DddD|DddD|DttN|NddD"),
        TP(SV_TANPURA_M, 74),
        M(SV_HARMONIUM, 84, 4, 0, "G-RSN,RG-MPDNDPM(GR)")}},
    {"TEENTAAL DRT", 6 /* KAFI */, 168, 4, 16, 0, 1, 0, 70, 30, 76, {
        T(100, "DddD|DddD|DttN|NddD"),
        TP(SV_TANPURA_M, 70),
        M(SV_SITAR, 92, 4, 0, "R-gmP-DP(mg)RS-n,SRg")}},
    {"EKTAAL", 2 /* BHUPALI */, 72, 4, 12, 0, 1, 0, 84, 34, 82, {
        T(100, "dd|(DG)(TTKN)|UN|KN|(DG)(TTKN)|dN"),
        TP(SV_TANPURA_M, 76),
        M(SV_SANTOOR, 88, 6, 2, "GRSD,SRGPDPGR")}},
    {"CHAUTAAL", 8 /* BHAIRAV */, 88, 4, 12, 0, 1, 0, 86, 30, 82, {
        T(104, "DD|dN|(KN)D|dN|(TN)(KN)|(Gt)(GN)"),
        TP(SV_TANPURA_M, 78),
        M(SV_RUDRA_VEEN, 90, 6, 0, "S-GmP-d-PmGr")}},
    {"TILWADA", 14 /* MALKAUNS */, 60, 4, 16, 0, 1, 0, 88, 34, 84, {
        T(96, "D(TTKN)dd|DDtt|N(TTKN)dd|DDdd"),
        TP(SV_TANPURA_M, 78),
        M(SV_SARANGI, 86, 6, 0, "g-mgS-n,Sgmd-ndmg")}},
    {"KEHERWA", 4 /* KHAMAJ */, 100, 2, 8, 8, 0, 0, 70, 28, 72, {
        T(100, "D+JGNT|N+JKdN"),
        TP(SV_TANPURA_M, 66),
        M(SV_HARMONIUM, 86, 3, 0, "GmP-DPmGmGRSRG--GmPDnDP-mGRGS---")}},
    {"DADRA", 22 /* PAHADI */, 176, 4, 6, 0, 0, 0, 80, 34, 80, {
        T(100, "DdN|DTN"),
        TP(SV_TANPURA_M, 70),
        M(SV_SANTOOR, 88, 6, 2, "GRSD,P,D,S-RGP(GR)")}},
    {"BHAJANI", 7 /* BHAIRAVI */, 108, 2, 8, 6, 0, 0, 74, 30, 74, {
        T(100, "d+J--N|d+JdN-"),
        TP(SV_TANPURA_M, 64),
        M(SV_BHAJAN_HAR, 86, 4, 0, "SrgmP-mgmgrgS---gmPdndP-mgrgrS--"),
        DR(SV_DHOLAK, 82, "X..x..x.X.x...x.")}},
    {"ADDHA", 6 /* KAFI */, 96, 4, 16, 0, 1, 0, 80, 30, 78, {
        T(100, "D(-d)(-D)D|D(-d)(-D)D|D(-t)(-N)N|N(-d)(-D)D"),
        TP(SV_TANPURA_M, 72),
        M(SV_SARANGI, 86, 5, 0, "P-(mg)R(gm)P-PnDPmgR(n,S)R")}},
    {"QAWWALI", 17 /* BHIMPALASI */, 96, 2, 8, 10, 0, 10, 72, 30, 74, {
        T(100, "D-dN|dD-N"),
        TP(SV_TANPURA_M, 60),
        M(SV_QAWWALI_HR, 82, 3, 0, "n,SgmP-mgmgRS--n,SgmPnDPm-gmgRS---"),
        CL(86, "....C.......C...C.......C.....CC"),
        DR(SV_DHOLAK, 78, "X...x.x.X...x.xx")}},
    {"GARBA", 3 /* BILAWAL */, 172, 4, 6, 0, 0, 1, 70, 30, 72, {
        T(80, "D+J-N|D+J-N"),
        DR(SV_DHOL, 92, "X.......x...X...x...x..."),
        M(SV_SHEHNAI, 80, 3, 1, "G-G(mG)RSR-GmP-"),
        CL(70, "............C...........C......................."),
        CH(SV_STRINGS_FS, 62, "S-----P,--S--")}},
    {"BHANGRA", 4 /* KHAMAJ */, 100, 2, 8, 12, 0, 1, 68, 30, 70, {
        DR(SV_DHOL, 96, "X..x..X.X..x..x."),
        M(SV_TUMBI, 88, 2, 1, "S'S'(PS')S'.(S'P)S'.S'S'(PS')S'.(nP)S'."),
        T(64, "D-TN|D-TN"),
        CL(76, "....C.......C..."),
        BS(SV_DISCO_BASS, 84, "S-.S.SP,.S-.S.n,P,.")}},
    {"DANDIYA", 4 /* KHAMAJ */, 122, 2, 8, 6, 0, 0, 70, 30, 72, {
        T(96, "DGNT|NKdN"),
        DR(SV_KARTAL, 74, "..x...x...x...x."),
        M(SV_BANSURI, 84, 4, 1, "GmP-D-PmG-mGR-S-GmPDnDP-mGRGS---"),
        DR(SV_DHOLAK, 80, "X.....x.X...x...")}},
    {"LAVANI", 7 /* BHAIRAVI */, 140, 2, 8, 4, 0, 0, 64, 28, 68, {
        DR(SV_DHOLAK, 96, "X.x.X.x.X.x.Xxx."),
        M(SV_EKTARA, 80, 2, 0, "S(SS)S(SS)S(SS)P,(SS)"),
        T(70, "DGNT|NKdN"),
        M(SV_HARMONIUM, 82, 3, 0, "SrgmP-mgrgrS----gmPdPmgrgrSn,S---")}},
    {"FILMI 70S", 22 /* PAHADI */, 104, 2, 8, 6, 0, 0, 76, 34, 78, {
        T(92, "DGNT|NKdN"),
        BS(SV_DISCO_BASS, 86, "S.P,.S.P,(D,P,)S.P,.G,.P,."),
        CH(SV_FILM_STRNG, 66, "S-------m,---P,---"),
        M(SV_SANTOOR, 86, 6, 2, "G-PGRSD,-SRG-PDPGR-SRG---......(D,S)R")}},
    {"RIYAAZ", 1 /* YAMAN */, 80, 4, 16, 0, 1, 0, 80, 30, 76, {
        TP(SV_TANPURA_M, 90),
        T(64, "DddD|DddD|DttN|NddD")}},
};
#undef T
#undef TP
#undef M
#undef BS
#undef DR
#undef CL
#undef CH

/* Sargam to semitones above Sa. */
static int swara(char c)
{
    static const char tokens[] = "SrRgGmMPdDnN";
    const char *at = c ? strchr(tokens, c) : NULL;
    return at ? (int)(at - tokens) : -1;
}
static unsigned sargam_mode;
/* Split the next whitespace token (also "(" and ")") from *s into out. */
static unsigned next_token(const char **s, char out[12])
{
    const char *p = *s;
    while (*p == ' ' || *p == '|') ++p;
    unsigned n = 0;
    if (*p == '(' || *p == ')') out[n++] = *p++;
    else if (sargam_mode == 2 && *p) {
        out[n++] = *p++;
        while (*p == '+' && p[1] && n < 10) { out[n++] = *p++; out[n++] = *p++; }
    } else if (sargam_mode && *p) {
        /* Sargam is written without spaces: one swara plus its saptak marks. */
        out[n++] = *p++;
        while ((*p == '\'' || *p == ',') && n < 11) out[n++] = *p++;
    } else
        while (*p && *p != ' ' && *p != '|' && *p != '(' && *p != ')' && n < 11) out[n++] = *p++;
    out[n] = 0;
    *s = p;
    return n;
}
/* Expand one text pattern into (step, value, subdivision) events. The
 * callback receives each token positioned at its first step and length. */
typedef void (*event_fn)(struct groove_project *p, unsigned track, const char *token,
                         unsigned step, unsigned length, unsigned matra, unsigned sub);
static unsigned expand(struct groove_project *p, unsigned track, const char *text, unsigned first,
                       unsigned spm, unsigned limit, event_fn emit)
{
    const char *s = text;
    unsigned step = first, matra = 0;
    char token[12];
    while (step < limit && next_token(&s, token)) {
        if (token[0] == '(') {
            /* Count members, then divide the matra between them. */
            const char *scan = s; unsigned count = 0; char t[12];
            while (next_token(&scan, t) && t[0] != ')') ++count;
            unsigned at = 0;
            while (next_token(&s, token) && token[0] != ')') {
                unsigned a = step + at * spm / (count ? count : 1);
                unsigned b = step + (at + 1) * spm / (count ? count : 1);
                if (b > a && a < limit) emit(p, track, token, a, b - a, matra, at);
                ++at;
            }
        } else emit(p, track, token, step, spm, matra, 0);
        step += spm; ++matra;
    }
    return step - first;
}
static unsigned cycle_steps; /* Steps per taal cycle for accents. */
static void tabla_event(struct groove_project *p, unsigned track, const char *token,
                        unsigned step, unsigned length, unsigned matra, unsigned sub)
{
    (void)length;
    unsigned mask = 0;
    for (const char *t = token; *t; ++t) {
        const char *at = *t != '+' ? strchr(bol_codes, *t) : NULL;
        if (at) mask |= bol_masks[at - bol_codes];
    }
    if (!mask) return;
    struct groove_step *c = &p->step[track][step];
    c->drums |= (uint16_t)mask;
    unsigned in_cycle = step % cycle_steps;
    c->velocity = (uint8_t)(in_cycle == 0 ? 124 : sub ? 82 : (matra % 4) == 0 ? 108 : 94);
    c->note = 0;
}
static uint8_t base_note = 60;
static unsigned melody_chord;
static int last_note[GROOVE_TRACKS];
static unsigned last_step[GROOVE_TRACKS];
/* Close the previous note: hold it to the step before `step`. */
static void melody_close(struct groove_project *p, unsigned track, unsigned step)
{
    if (last_note[track] < 0) return;
    unsigned start = last_step[track];
    struct groove_step *c = &p->step[track][start];
    unsigned gate = 13;
    if (step > start + 1) {
        /* Tie through the hold, then end on the last step at the same pitch. */
        c->drums = (uint16_t)((c->drums & ~(15U << 5)) | (15U << 5) | (1U << 12));
        struct groove_step *end = &p->step[track][step - 1];
        end->note = c->note; end->velocity = c->velocity;
        end->drums = (uint16_t)((c->drums & 31U) | (gate << 5));
    } else c->drums = (uint16_t)((c->drums & ~(15U << 5)) | (gate << 5));
    last_note[track] = -1;
}
static void melody_event(struct groove_project *p, unsigned track, const char *token,
                         unsigned step, unsigned length, unsigned matra, unsigned sub)
{
    (void)length; (void)matra;
    if (token[0] == '-') return;           /* Hold: the open note continues. */
    melody_close(p, track, step);
    if (token[0] == '.') return;
    int s = swara(token[0]);
    if (s < 0) return;
    int note = base_note + s;
    for (const char *m = token + 1; *m; ++m) note += *m == '\'' ? 12 : *m == ',' ? -12 : 0;
    if (note < 0 || note > 120) return;
    struct groove_step *c = &p->step[track][step];
    c->note = (uint8_t)note;
    c->velocity = (uint8_t)(step % cycle_steps == 0 ? 104 : sub ? 84 : 94);
    c->drums = (uint16_t)melody_chord;
    last_note[track] = note; last_step[track] = step;
}
static unsigned drum_low, drum_high;
static void step_string(struct groove_project *p, unsigned track, const char *text, unsigned steps,
                        unsigned kind)
{
    unsigned n = (unsigned)strlen(text);
    for (unsigned i = 0; n && i < steps; ++i) {
        char c = text[i % n];
        struct groove_step *cell = &p->step[track][i];
        if (kind == CLAPS) {
            unsigned mask = c == 'C' ? 1U << D8_CP : c == 'R' ? 1U << D8_RS : c == 'B' ? 1U << D8_CB : 0;
            if (mask) { cell->drums = (uint16_t)mask; cell->velocity = 100; cell->note = 0; }
        } else if (c == 'X' || c == 'x') {
            cell->note = (uint8_t)(c == 'X' ? drum_low : drum_high);
            cell->velocity = (uint8_t)(c == 'X' ? 116 : 92);
            cell->drums = (uint16_t)(8U << 5);
        }
    }
}
static void fm_voice(struct groove_preset *p, unsigned program)
{
    groove_fm_program(p->data, program);
    p->program = (uint8_t)program;
    p->modified = 0;
}
static void preset(struct groove_preset *p, const struct part *v, unsigned root)
{
    memset(p, 0, sizeof *p);
    p->volume = v->level; p->modified = 1;
    p->controls.envelope[2] = 100;
    if (v->kind == TABLA) {
        p->type = GROOVE_SAMPLE;
        p->sampler_pads = SAMPLE_DRUM_PADS;
        static const uint8_t levels[SAMPLE_DRUM_PADS] = {104, 98, 92, 96, 88, 94, 102, 66};
        static const uint8_t chokes[SAMPLE_DRUM_PADS] = {2, 1, 1, 1, 1, 2, 2, 0};
        for (unsigned pad = 0; pad < SAMPLE_DRUM_PADS; ++pad) {
            uint8_t *pot = p->data + pad * SAMPLE_DRUM_PARAMS;
            for (unsigned i = 0; i < SAMPLE_DRUM_PARAMS; ++i) pot[i] = (uint8_t)sampledrum_param(i)->def;
            pot[SAMPLE_DRUM_LEVEL] = levels[pad];
            pot[SAMPLE_DRUM_CHOKE] = chokes[pad];
            /* Dayan strokes are recorded at C: tune them to the project Sa. */
            if (pad >= P_NA && pad <= P_TE) pot[SAMPLE_DRUM_TUNE] = (uint8_t)(24 + (root > 6 ? (int)root - 12 : (int)root));
            pot[SAMPLE_DRUM_VELOCITY_LPF] = 40;
        }
    } else if (v->kind == CLAPS) {
        p->type = GROOVE_808;
        unsigned at = D8_NUM;
        for (unsigned variant = 0; variant < 2; ++variant)
            for (unsigned part = 0; part <= D8_NUM; ++part)
                for (int i = 0; i < drum808_nparams((int)part); ++i) {
                    const fm1_param_t *d = drum808_param((int)part, i);
                    unsigned value = d->def;
                    if (!strcmp(d->name, "Sound")) value = variant;
                    if (part < D8_NUM && !strcmp(d->name, "Rev")) value = part == D8_CP ? 30 : 10;
                    p->data[at++] = (uint8_t)value;
                }
    } else {
        p->type = GROOVE_DX7;
        fm_voice(p, v->program);
        if (v->kind == BASS) p->controls.mono = 1;
    }
    p->data[209] = v->sends;
}
const char *groove_factory_name(unsigned index)
{
    return index < GROOVE_FACTORY_PROJECTS ? projects[index].name : NULL;
}
/* Raga (raga.c index) and intonation that screen.c applies after loading a
 * factory project; RAGA_OFF for an invalid index. */
unsigned groove_factory_raga(unsigned index, unsigned *shruti)
{
    if (index >= GROOVE_FACTORY_PROJECTS) return 0;
    if (shruti) *shruti = projects[index].shruti;
    return projects[index].raga;
}
int groove_factory_build(unsigned index, struct groove_project *p)
{
    if (!p || index >= GROOVE_FACTORY_PROJECTS) return GROOVE_PROJECT_INVALID;
    const struct project *s = &projects[index];
    memset(p, 0, sizeof *p);
    memset(p->name, ' ', sizeof p->name); memcpy(p->name, s->name, strlen(s->name));
    p->tempo = s->bpm;
    unsigned cycle = s->spm * s->matras, steps = cycle;
    while (steps * 2 <= 64) steps *= 2;
    if (steps > 64 || steps % 16) return GROOVE_PROJECT_INVALID;
    cycle_steps = cycle;
    p->effects[0] = s->reverb;
    p->effects[1] = GROOVE_DELAY_DEFAULT;
    p->effects[2] = s->feedback; p->effects[3] = s->fx_level;
    groove_sequence_defaults(&p->sequence); p->sequence.swing = s->swing;
    groove_project_arp_defaults(p);
    unsigned count = 0;
    while (count < 5 && s->part[count].level) ++count;
    p->mute = (uint8_t)(255U << count);
    for (unsigned t = 0; t < GROOVE_TRACKS; ++t) {
        if (t >= count) {
            /* Unused tracks stay empty, muted and on the small PSG engine. */
            struct groove_preset *e = &p->preset[t];
            e->type = GROOVE_PSG; e->volume = 100; e->modified = 1;
            e->controls.envelope[2] = 100;
            e->program = e->data[0] = 0; e->data[1] = 16; e->data[2] = 24; e->data[3] = 38;
            e->sequence_pages = (uint8_t)(steps == 64 ? 0 : steps / 16);
            continue;
        }
        const struct part *v = &s->part[t];
        preset(&p->preset[t], v, 0);
        p->preset[t].sequence_pages = (uint8_t)(steps == 64 ? 0 : steps / 16);
        last_note[t] = -1;
        if (v->kind == TABLA) {
            sargam_mode = 2;
            for (unsigned at = 0; at < steps; at += cycle) {
                expand(p, t, v->text, at, s->spm, steps, tabla_event);
            }
            sargam_mode = 0;
        } else if (v->kind == TANPURA) {
            /* Four strings, about one pluck per 1.1 s, aligned to whole matras. */
            static const int8_t strings[4] = {-5, 0, 0, -12};
            unsigned step_ms = 15000U / s->bpm, spacing = s->spm;
            while ((spacing + s->spm) * step_ms <= 1250U) spacing += s->spm;
            for (unsigned at = 0, n = 0; at < steps; at += spacing, ++n) {
                struct groove_step *c = &p->step[t][at];
                c->note = (uint8_t)(60 + strings[n % 4]);
                c->velocity = (uint8_t)(n % 4 == 3 ? 100 : 88);
                c->drums = (uint16_t)(15U << 5);
            }
        } else if (v->kind == MELODY || v->kind == BASS || v->kind == CHORDS) {
            base_note = (uint8_t)(v->kind == BASS ? 48 : 60);
            melody_chord = v->kind == CHORDS ? 10U : s->chord;
            sargam_mode = 1;
            unsigned at = 0;
            while (at < steps) {
                unsigned used = expand(p, t, v->text, at, s->spm, steps, melody_event);
                if (!used) break;
                at += used;
            }
            sargam_mode = 0;
            melody_close(p, t, steps);
        } else if (v->kind == DRUMS) {
            /* Voice transposes differ: keep each drum in its natural register. */
            drum_low = v->program == SV_KARTAL ? 72 : 60;
            drum_high = v->program == SV_KARTAL ? 79 : v->program == SV_DHOL ? 70 : 74;
            step_string(p, t, v->text, steps, DRUMS);
        } else step_string(p, t, v->text, steps, CLAPS);
        /* Patterns written for 16 steps repeat over the whole length. */
    }
    return groove_project_valid(p) ? 0 : GROOVE_PROJECT_INVALID;
}
