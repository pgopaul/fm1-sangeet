/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "fm_patch.h"
#include "fm_factory.inc"
#include <string.h>

/* Expand once during startup, before the audio owners are running. MIDI
 * program changes then read SRAM without decompression or heap allocation. */
static uint8_t factory_raw[FM1_FM_PROGRAMS*128];
static unsigned factory_ready;
static FM1_DSP_CODE void factory_init(void)
{
    if (factory_ready) return;
    uint8_t *out=factory_raw;
    for (unsigned at=0;at<sizeof factory_packed;) {
        unsigned token=factory_packed[at++];
        if (token<128) *out++=(uint8_t)token;
        else {
            unsigned low=factory_packed[at++],distance=low&127U;
            if (low&128U) distance|=(unsigned)factory_packed[at++]<<7;
            for (unsigned n=token-128+3;n;--n) { *out=out[-(int)distance]; ++out; }
        }
    }
    /* Octave versions: move stored voices up to their final slots (from the
     * top, so nothing is overwritten), then copy each source voice, shift
     * TRANSPOSE (VMEM byte 117, 0..48) and mark its name LO/HI. */
    enum { VARIANTS = sizeof factory_variants/sizeof factory_variants[0] };
    unsigned stored=FACTORY_STORED,next=VARIANTS;
    for (unsigned dest=FM1_FM_PROGRAMS;dest--;) {
        if (next && (unsigned)factory_variants[next-1][0]==dest) { --next; continue; }
        memmove(factory_raw+dest*128,factory_raw+(--stored)*128,128);
    }
    for (unsigned i=0;i<VARIANTS;++i) {
        const int8_t *d=factory_variants[i];
        uint8_t *v=factory_raw+(unsigned)d[0]*128;
        memcpy(v,factory_raw+(unsigned)d[1]*128,128);
        int t=v[117]+d[2];
        v[117]=(uint8_t)(t<0?0:t>48?48:t);
        if (d[2]==12||d[2]==-12) { v[125]=' ';v[126]=d[2]<0?'L':'H';v[127]=d[2]<0?'O':'I'; }
        else v[126]='F'; /* TANPURA M up a fifth: TANPURA F. */
    }
    factory_ready=1;
}
FM1_DSP_CODE const uint8_t *groove_fm_factory_raw(unsigned program)
{
    factory_init();
    return factory_raw+(program%FM1_FM_PROGRAMS)*128;
}
FM1_DSP_CODE void groove_fm_factory(uint8_t p[156], unsigned program)
{
    groove_fm_unpack(p,groove_fm_factory_raw(program));
}
