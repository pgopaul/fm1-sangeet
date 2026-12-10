/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception
 * FM1 Sangeet: raga scales, shruti intonation and the panel key filter.
 *
 * Shruti offsets are cents away from equal temperament for the swaras
 * S r R g G m M P d D n N. The defaults follow common just ratios:
 * r 16/15, R 9/8, g 6/5, G 5/4, m 4/3, M 45/32, P 3/2, d 8/5, D 5/3,
 * n 16/9, N 15/8. Ragas that are usually sung with lower (ati-komal) swaras
 * override them, e.g. Bhairav re/dha and Todi re/ga/dha. These are a
 * practical starting point for riyaaz, not a claim about one true shruti. */
#include "raga.h"
#include "instrument.h"
#include <string.h>

#define S_ 0
#define r_ 1
#define R_ 2
#define g_ 3
#define G_ 4
#define m_ 5
#define M_ 6
#define P_ 7
#define d_ 8
#define D_ 9
#define n_ 10
#define N_ 11
#define NONE 255
#define M7(a,b,c,d,e,f,g) ((1u<<a)|(1u<<b)|(1u<<c)|(1u<<d)|(1u<<e)|(1u<<f)|(1u<<g))
#define M5(a,b,c,d,e) ((1u<<a)|(1u<<b)|(1u<<c)|(1u<<d)|(1u<<e))
#define M6(a,b,c,d,e,f) ((1u<<a)|(1u<<b)|(1u<<c)|(1u<<d)|(1u<<e)|(1u<<f))
#define M8(a,b,c,d,e,f,g,h) (M7(a,b,c,d,e,f,g)|(1u<<h))

static const struct raga_info ragas[] = {
    {"OFF - ALL 12 NOTES\0SrRgGmMPdDnNS'\0\0", 0x0fffu, NONE, NONE, 0, 0, 0, 0},
    {"YAMAN\0N,RGMDNS'\0S'NDPMGRS\0KALYANI", M7(S_,R_,G_,M_,P_,D_,N_), G_, N_, 0, 1, 1, 0},
    {"BHUPALI\0SRGPDS'\0S'DPGRS\0MOHANAM", M5(S_,R_,G_,P_,D_), G_, D_, 0, 1, 1, 0},
    {"BILAWAL\0SRGmPDNS'\0S'NDPmGRS\0SHANKARABHARANAM", M7(S_,R_,G_,m_,P_,D_,N_), D_, G_, 0, 2, 2, 0},
    {"KHAMAJ\0SGmPDNS'\0S'nDPmGRS\0", M8(S_,R_,G_,m_,P_,D_,n_,N_), G_, N_, 0, 3, 3, 0},
    {"DESH\0SRmPNS'\0S'nDPmGRS\0", M8(S_,R_,G_,m_,P_,D_,n_,N_), R_, P_, 0, 3, 3, 0},
    {"KAFI\0SRgmPDnS'\0S'nDPmgRS\0KHARAHARAPRIYA", M7(S_,R_,g_,m_,P_,D_,n_), P_, S_, 0, 4, 3, 0},
    {"BHAIRAVI\0SrgmPdnS'\0S'ndPmgrS\0HANUMATODI", M7(S_,r_,g_,m_,P_,d_,n_), m_, S_, 0, 5, 2, 0},
    {"BHAIRAV\0SrGmPdNS'\0S'NdPmGrS\0MAYAMALAVAGOWLA", M7(S_,r_,G_,m_,P_,d_,N_), d_, r_, 1, 6, 4, 0},
    {"MIYAN KI TODI\0SrgMPdNS'\0S'NdPMgrS\0", M7(S_,r_,g_,M_,P_,d_,N_), d_, g_, 2, 7, 2, 0},
    {"ASAVARI\0SRmPdS'\0S'ndPmgRS\0NATABHAIRAVI", M7(S_,R_,g_,m_,P_,d_,n_), d_, g_, 0, 8, 2, 0},
    {"MARWA\0N,rGMDNr'S'\0r'NDMGrS\0", M6(S_,r_,G_,M_,D_,N_), r_, D_, 3, 9, 5, 0},
    {"PURVI\0N,rGMPdNS'\0S'NdPMGmGrS\0", M8(S_,r_,G_,m_,M_,P_,d_,N_), G_, N_, 0, 10, 5, 0},
    {"PURIYA DHANASHREE\0N,rGMPdNS'\0S'NdPMGrS\0", M7(S_,r_,G_,M_,P_,d_,N_), P_, r_, 0, 10, 5, 0},
    {"MALKAUNS\0SgmdnS'\0S'ndmgS\0HINDOLAM", M5(S_,g_,m_,d_,n_), m_, S_, 0, 5, 6, 0},
    {"DURGA\0SRmPDS'\0S'DPmRS\0", M5(S_,R_,m_,P_,D_), m_, S_, 0, 2, 3, 0},
    {"BAGESHREE\0SgmDnS'\0S'nDmgRS\0", M7(S_,R_,g_,m_,P_,D_,n_), m_, S_, 0, 4, 7, 0},
    {"BHIMPALASI\0n,SgmPnS'\0S'nDPmgRS\0", M7(S_,R_,g_,m_,P_,D_,n_), m_, S_, 0, 4, 8, 0},
    {"DARBARI KANADA\0n,SRgmPdnS'\0S'dnPmPgmRS\0", M7(S_,R_,g_,m_,P_,d_,n_), R_, P_, 4, 8, 7, 0},
    {"BIHAG\0N,SGmPNS'\0S'NDPMPGmGRS\0", M8(S_,R_,G_,m_,M_,P_,D_,N_), G_, N_, 0, 2, 3, 0},
    {"HAMSADHWANI\0SRGPNS'\0S'NPGRS\0", M5(S_,R_,G_,P_,N_), S_, P_, 0, 2, 3, 0},
    {"SHIVRANJANI\0SRgPDS'\0S'DPgRS\0", M5(S_,R_,g_,P_,D_), P_, S_, 0, 4, 3, 0},
    {"PAHADI\0SRGPDS'\0S'DPGmGRS\0", M7(S_,R_,G_,m_,P_,D_,N_), S_, P_, 0, 2, 10, 0},
    {"KIRWANI\0SRgmPdNS'\0S'NdPmgRS\0", M7(S_,R_,g_,m_,P_,d_,N_), P_, S_, 0, 11, 3, 0},
    {"CHARUKESHI\0SRGmPdnS'\0S'ndPmGRS\0", M7(S_,R_,G_,m_,P_,d_,n_), P_, S_, 0, 12, 3, 0},
    {"JOG\0SGmPnS'\0S'nPmGmgS\0", M6(S_,g_,G_,m_,P_,n_), m_, S_, 0, 3, 3, 0},
    {"MEGH\0SRmPnS'\0S'nPmRS\0MADHYAMAVATI", M5(S_,R_,m_,P_,n_), R_, P_, 0, 4, 9, 0},
    {"MIYAN KI MALHAR\0SmRPnDNS'\0S'nPmPgmRS\0", M8(S_,R_,g_,m_,P_,D_,n_,N_), m_, S_, 0, 4, 9, 0},
    {"LALIT\0N,rGmMdS'\0r'NdMmGrS\0", M7(S_,r_,G_,m_,M_,d_,N_), m_, S_, 1, 10, 4, 0},
    {"MADHUVANTI\0N,SgMPNS'\0S'NDPMgRS\0", M7(S_,R_,g_,M_,P_,D_,N_), P_, S_, 0, 7, 8, 0},
    {"PILU\0N,SgmPNS'\0S'nDPmGgRS\0", (uint16_t)(0x0fffu & ~((1u << r_) | (1u << M_))), g_, N_, 0, 4, 10, 0},
    {"KALAVATI\0SGPDnS'\0S'nDPGS\0", M5(S_,G_,P_,D_,n_), P_, S_, 0, 3, 3, 0},
    {"SOHINI\0SGMDNS'\0S'NDMGrS\0", M6(S_,r_,G_,M_,D_,N_), D_, G_, 3, 9, 4, 0},
};
enum { RAGA_COUNT = sizeof ragas / sizeof ragas[0] };

/* Shruti tables: just ratios, then ati-komal variants (Bhairav/Lalit, Todi,
 * Marwa/Sohini, Darbari). */
static const int8_t shruti[5][12] = {
    {0, 12, 4, 16, -14, -2, -10, 2, 14, -16, -4, -12},
    {0, -10, 4, 16, -14, -2, -10, 2, -8, -16, -4, -12},
    {0, -10, 4, -6, -14, -2, -10, 2, -8, -16, -4, -12},
    {0, -10, 4, 16, -14, -2, -10, 2, 14, -16, -4, -12},
    {0, 12, 4, -6, -14, -2, -10, 2, -8, -16, -4, -12}};
static const char *field(unsigned index, unsigned n)
{
    const char *s = ragas[index].text;
    while (n--) s += strlen(s) + 1;
    return s;
}
const char *raga_name(unsigned index) { return index < RAGA_COUNT ? field(index, 0) : ""; }
const char *raga_aroha(unsigned index) { return index < RAGA_COUNT ? field(index, 1) : ""; }
const char *raga_avaroha(unsigned index) { return index < RAGA_COUNT ? field(index, 2) : ""; }
/* "THAAT  TIME  = CARNATIC NAME" (or "MELA NN"), composed into out[40]. */
void raga_family(unsigned index, char out[40])
{
    static const char thaats[] = "EQUAL TEMPERAMENT\0KALYAN\0BILAWAL\0KHAMAJ\0KAFI\0BHAIRAVI\0BHAIRAV\0TODI\0"
        "ASAVARI\0MARWA\0PURVI\0KIRWANI\0CHARUKESHI\0MELA \0JANYA OF MELA ";
    static const char times[] = "\0EVENING\0MORNING\0NIGHT\0DAWN\0SUNSET\0LATE NIGHT\0MIDNIGHT\0AFTERNOON\0"
        "MONSOON\0LIGHT\0FIRST LESSONS";
    out[0] = 0;
    if (index >= RAGA_COUNT) return;
    const struct raga_info *r = &ragas[index];
    const char *t = thaats;
    for (unsigned n = r->thaat; n; --n) t += strlen(t) + 1;
    strcpy(out, t);
    if (r->mela) { char *e = out + strlen(out); e[0] = (char)('0' + r->mela / 10); e[1] = (char)('0' + r->mela % 10); e[2] = 0; }
    t = times;
    for (unsigned n = r->time; n; --n) t += strlen(t) + 1;
    if (*t) { strcat(out, "  "); strcat(out, t); }
    t = field(index, 3);
    if (*t) { strcat(out, "  = "); strcat(out, t); }
}
static unsigned current, root, tune = RAGA_TUNE_EQUAL, keys = RAGA_KEYS_ALL;

unsigned raga_count(void) { return RAGA_COUNT; }
const struct raga_info *raga_get(unsigned index) { return index < RAGA_COUNT ? &ragas[index] : NULL; }
int raga_find(const char *name)
{
    if (!name) return -1;
    for (unsigned i = 0; i < RAGA_COUNT; ++i)
        if (!strcmp(ragas[i].text, name)) return (int)i;
    return -1;
}
unsigned raga_current(void) { return current; }
unsigned raga_root(void) { return root; }
unsigned raga_tune_mode(void) { return tune; }
unsigned raga_keys_mode(void) { return keys; }

int raga_swara_cents(unsigned swara)
{
    if (swara >= 12 || tune != RAGA_TUNE_SHRUTI || current == RAGA_OFF) return 0;
    return shruti[ragas[current].shruti][swara];
}
int raga_reapply(void)
{
    struct groove_tuning t;
    memset(&t, 0, sizeof t);
    for (unsigned swara = 0; swara < 12; ++swara) {
        int c = raga_swara_cents(swara);
        t.main[(root + swara) % 12U] = (int8_t)c;
        t.alt[(root + swara) % 12U] = (int8_t)c;
    }
    int result = 0;
    for (unsigned track = 0; track < GROOVE_TRACKS; ++track)
        if (groove_tuning_set(track, &t) < 0) result = -1;
    return result;
}
int raga_select(unsigned index, unsigned new_root, unsigned new_tune, unsigned new_keys)
{
    current = index < RAGA_COUNT ? index : RAGA_OFF;
    root = new_root % 12U;
    tune = new_tune < RAGA_TUNE_MODES ? new_tune : RAGA_TUNE_EQUAL;
    keys = new_keys < RAGA_KEYS_MODES ? new_keys : RAGA_KEYS_ALL;
    return raga_reapply();
}
static unsigned wrap(int value, unsigned n) { return (unsigned)((value % (int)n + (int)n) % (int)n); }
int raga_edit(unsigned parameter, int delta)
{
    if (!delta) return 0;
    switch (parameter) {
    case 0: return raga_select(wrap((int)current + delta, RAGA_COUNT), root, tune, keys);
    case 1: return raga_select(current, wrap((int)root + delta, 12), tune, keys);
    case 2: return raga_select(current, root, wrap((int)tune + delta, RAGA_TUNE_MODES), keys);
    case 3: return raga_select(current, root, tune, wrap((int)keys + delta, RAGA_KEYS_MODES));
    default: return -1;
    }
}
unsigned raga_swara(unsigned note, int *saptak)
{
    /* Madhya saptak starts at Sa in the octave of middle C (MIDI 60). */
    int from_sa = (int)note - (60 + (int)root);
    if (saptak) *saptak = from_sa < 0 ? -1 : from_sa >= 12 ? 1 : 0;
    return wrap(from_sa, 12);
}
unsigned raga_filter(unsigned note)
{
    if (note >= 128 || current == RAGA_OFF || keys == RAGA_KEYS_ALL) return note;
    uint16_t mask = ragas[current].mask;
    unsigned swara = raga_swara(note, NULL);
    if (mask & (1U << swara)) return note;
    if (keys == RAGA_KEYS_LOCK) return 255;
    /* Snap to the nearest raga swara; a tie resolves downward. */
    for (unsigned distance = 1; distance < 12; ++distance) {
        if (mask & (1U << wrap((int)swara - (int)distance, 12)))
            return note >= distance ? note - distance : 255;
        if (mask & (1U << ((swara + distance) % 12U)))
            return note + distance < 128 ? note + distance : 255;
    }
    return note;
}
char raga_swara_letter(unsigned swara)
{
    static const char letters[12] = {'S','R','R','G','G','M','M','P','D','D','N','N'};
    return swara < 12 ? letters[swara] : '?';
}
unsigned raga_swara_komal(unsigned swara) { return swara == 1 || swara == 3 || swara == 8 || swara == 10; }
unsigned raga_swara_tivra(unsigned swara) { return swara == 6; }
