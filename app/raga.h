/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * FM1 Sangeet: raga scales, shruti intonation and sargam names. */
#ifndef FM1_RAGA_H
#define FM1_RAGA_H
#include <stdint.h>

/* Swara order used everywhere: S r R g G m M P d D n N (0..11 semitones
 * above Sa). Lower case is komal; M is tivra Ma. */
enum { RAGA_OFF = 0 };
enum { RAGA_TUNE_EQUAL, RAGA_TUNE_SHRUTI, RAGA_TUNE_MODES };
enum { RAGA_KEYS_ALL, RAGA_KEYS_LOCK, RAGA_KEYS_SNAP, RAGA_KEYS_MODES };

struct raga_info {
    /* "NAME\0AROHA\0AVAROHA\0CARNATIC NAME": read with the accessors.
     * Sargam tokens, see sargam() in screen.c. */
    const char *text;
    uint16_t mask;        /* Bit n set: swara n semitones above Sa is used. */
    uint8_t vadi, samvadi;/* Semitones above Sa; 255 when not applicable. */
    uint8_t shruti;       /* Row of the shruti offset table in raga.c. */
    uint8_t thaat, time, mela; /* Indexes into raga_family()'s word lists. */
};

unsigned raga_count(void);
const struct raga_info *raga_get(unsigned index);
int raga_find(const char *name); /* -1 when absent or NULL. */
const char *raga_name(unsigned index);
void raga_family(unsigned index, char out[40]);
const char *raga_aroha(unsigned index);
const char *raga_avaroha(unsigned index);

/* Session state; tuning reaches the engine through groove_tuning_set. */
unsigned raga_current(void);
unsigned raga_root(void);     /* Sa as a pitch class, 0 = C. */
unsigned raga_tune_mode(void);
unsigned raga_keys_mode(void);
/* Select and apply to all eight tracks. Returns 0, or <0 when the engine
 * rejected a table (state is still updated so the page stays consistent). */
int raga_select(unsigned index, unsigned root, unsigned tune, unsigned keys);
int raga_edit(unsigned parameter, int delta); /* 0 raga, 1 Sa, 2 tuning, 3 keys. */
int raga_reapply(void);

/* Panel key filter for melodic tracks: returns the note to play, or 255 when
 * the key is outside the raga in LOCK mode. Unchanged with RAGA_OFF/ALL. */
unsigned raga_filter(unsigned note);
/* Swara index (0..11) of a MIDI note relative to the current Sa and its
 * saptak: -1 mandra, 0 madhya (Sa at or above middle C's octave), +1 taar. */
unsigned raga_swara(unsigned note, int *saptak);
/* One-letter-plus-mark name: "S","R","G","M","P","D","N" with komal flag. */
char raga_swara_letter(unsigned swara);
unsigned raga_swara_komal(unsigned swara);
unsigned raga_swara_tivra(unsigned swara);
int raga_swara_cents(unsigned swara); /* Current offset that is applied. */
/* Factory project raga name and intonation (presets.c). */
unsigned groove_factory_raga(unsigned index, unsigned *shruti);
#endif
