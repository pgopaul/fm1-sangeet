"""FM1 Sangeet DX7 voice library: 96 new Indian / film voices + 32 stock M-VAVE voices.

Each voice is built from operators op1..op6 (op1 = DX7 operator 1). Algorithms are
DX7 numbers 1..32. Levels/rates are DX7 0..99. Pitch EG level 50 is centre; one
level step is about 37.5 cents (FM1 engine pitch table).
"""
import copy

def op(ratio=1.0, ol=99, r=(99, 50, 35, 50), l=(99, 85, 0, 0), det=7, kvs=2, rs=1, ams=0,
       fixed=None, bp=39, ld=0, rd=0, lc=0, rc=0):
    o = dict(r=list(r), l=list(l), bp=bp, ld=ld, rd=rd, lc=lc, rc=rc, rs=rs, det=det, ams=ams,
             kvs=kvs, ol=ol, mode=0, coarse=1, fine=0)
    if fixed is not None:            # fixed frequency in Hz (approximate)
        import math
        o['mode'] = 1
        dec = max(0, min(3, int(math.floor(math.log10(fixed)))))
        fine = round(100 * (math.log10(fixed) - dec))
        if fine > 99: fine = 99
        o['coarse'] = dec; o['fine'] = fine
    else:
        if ratio < 1.0:
            o['coarse'] = 0; o['fine'] = max(0, min(99, round((ratio / 0.5 - 1) * 100)))
        else:
            c = int(ratio)
            while c > 1 and (ratio / c - 1) * 100 > 99: c -= 1
            o['coarse'] = min(31, c); o['fine'] = max(0, min(99, round((ratio / c - 1) * 100)))
    return o

OFF = dict(ol=0)

def voice(name, alg, ops, fb=0, pr=(99, 99, 99, 99), pl=(50, 50, 50, 50), lfs=35, lfd=0, pmd=0,
          amd=0, lfw=0, pms=0, lks=0, oks=1, trn=24):
    assert len(ops) == 6, name
    full = []
    for o in ops:
        if o is OFF or o == OFF: o = op(ol=0)
        full.append(o)
    # VMEM stores operator 6 first.
    return dict(name=name[:10], alg=alg - 1, fb=fb, oks=oks, ops=list(reversed(full)), pr=list(pr),
                pl=list(pl), lfs=lfs, lfd=lfd, pmd=pmd, amd=amd, lks=lks, lfw=lfw, pms=pms, trn=trn)

# Envelope shorthands -------------------------------------------------------
def pluck_env(decay=26, release=34, sustain=0, body=91):
    return dict(r=(99, 45, decay, release), l=(99, body, sustain, 0))
def bloom_env(rise=24, peak=92, start=72, decay=20, release=45):
    return dict(r=(70, rise, decay, release), l=(start, peak, 0, 0))
def sus_env(attack=80, decay=40, sustain=90, release=60, peak=99):
    return dict(r=(attack, decay, 30, release), l=(peak, sustain, sustain, 0))
def perc_env(decay=55, tail=30, release=50, body=60):
    return dict(r=(99, decay, tail, release), l=(99, body, 0, 0))

def E(**k):
    return k

LIB = []
def add(v):
    LIB.append(v); return v

# ---------------------------------------------------------------------------
# Plucked strings with jawari: ALG 3 = (op3->op2->op1) + (op6->op5->op4), fb op6.
def jawari(name, body=26, buzz=72, bloom=86, pick=66, pick_ratio=3.0, fb=6, bump=51,
           decay=21, release=32, trn=24, det=10, second=88, warm=0, scoop=False, kvs_mod=3):
    rel = release
    o1 = op(1, 99, **pluck_env(decay, rel, body=91), kvs=2, rs=3)
    o2 = op(1, 80 - warm, r=(99, 52, decay + 6, rel), l=(99, 72, 30, 0), kvs=kvs_mod, rs=3, rd=20)
    o3 = op(pick_ratio, pick, r=(99, 82, 45, 60), l=(99, 20, 0, 0), kvs=4, rs=3, rd=30)
    o4 = op(1, second, **pluck_env(decay - 2, rel, body=92), det=det, kvs=2, rs=3)
    o5 = op(1, bloom - warm, **bloom_env(rise=body, peak=94, start=60, decay=decay - 2, release=rel), kvs=kvs_mod, rs=3, rd=25)
    o6 = op(1, buzz - warm, r=(99, 40, decay, rel), l=(99, 88, 40, 0), kvs=2, rs=3, rd=20)
    pl = (bump, 50, 50, 50) if not scoop else (47, 50, 50, 50)
    pr = (99, 70, 99, 99) if not scoop else (99, 55, 99, 99)
    return voice(name, 3, [o1, o2, o3, o4, o5, o6], fb=fb, pr=pr, pl=pl, lfs=34, lfd=60, pmd=0, pms=3, trn=trn)

add(jawari("SITAR"))
add(jawari("SITAR BRT", buzz=80, bloom=92, pick=72, fb=7))
add(jawari("SITAR ALAP", body=20, buzz=64, bloom=80, pick=55, decay=22, release=50, warm=4))
s = jawari("SITAR+SWAR", buzz=74, bloom=88)
# Sympathetic taraf shimmer: second stack an octave+fifth up, slow decay, detuned.
s['ops'][5 - 3] = op(3.0, 70, r=(70, 30, 20, 40), l=(80, 70, 0, 0), det=12, kvs=1, rs=2)  # op4 index in reversed list
add(s)
add(jawari("SURBAHAR", body=18, buzz=70, bloom=84, pick=58, decay=20, release=40, trn=12, warm=2))
add(jawari("SAROD", buzz=52, bloom=74, pick=78, pick_ratio=2.0, fb=4, bump=52, decay=28, det=8, second=80))
add(jawari("SAROD SOFT", buzz=46, bloom=68, pick=62, pick_ratio=2.0, fb=3, bump=51, decay=27, det=8, second=78, warm=3))

# Hammered dulcimer: ALG 5 three pairs; courses detuned; bright metallic mod.
def santoor(name, bright=78, decay=30, roll=False, warm=0, trn=24):
    o1 = op(1, 99, r=(99, 52, decay, 36), l=(99, 88, 0, 0), kvs=2, rs=3)
    o2 = op(3.0, bright - warm, r=(99, 70, decay + 10, 50), l=(99, 50, 0, 0), kvs=4, rs=3, rd=30)
    o3 = op(1, 94, r=(99, 50, decay - 1, 36), l=(99, 88, 0, 0), det=11, kvs=2, rs=3)
    o4 = op(1, bright - 6 - warm, r=(99, 60, decay + 6, 48), l=(99, 55, 0, 0), kvs=3, rs=3, rd=20)
    o5 = op(2, 76, r=(99, 60, decay + 4, 40), l=(99, 80, 0, 0), det=3, kvs=2, rs=3)
    o6 = op(5.0, 62 - warm, r=(99, 85, 50, 60), l=(99, 10, 0, 0), kvs=4, rs=3, rd=30)
    v = voice(name, 5, [o1, o2, o3, o4, o5, o6], fb=2, trn=trn)
    if roll:
        v.update(lfs=80, amd=18, lfw=0, pms=0)
        for o in v['ops']: o['ams'] = 1 if o['ol'] >= 90 else 0
    return v

add(santoor("SANTOOR"))
add(santoor("SANTOOR WRM", bright=70, decay=27, warm=6))

def swarmandal(name):
    o1 = op(1, 99, r=(99, 40, 22, 30), l=(99, 80, 0, 0), kvs=2, rs=2)
    o2 = op(4.0, 70, r=(99, 60, 30, 40), l=(99, 60, 0, 0), kvs=3, rs=2)
    o3 = op(1, 90, r=(99, 40, 21, 30), l=(99, 82, 0, 0), det=12, kvs=2, rs=2)
    o4 = op(2.0, 72, r=(99, 50, 26, 40), l=(99, 60, 0, 0), kvs=3, rs=2)
    o5 = op(2, 80, r=(99, 42, 22, 30), l=(99, 80, 0, 0), det=2, kvs=2, rs=2)
    o6 = op(7.0, 55, r=(99, 70, 40, 50), l=(99, 30, 0, 0), kvs=4, rs=2)
    return voice(name, 5, [o1, o2, o3, o4, o5, o6], fb=1, lfs=30, pmd=3, pms=2)
add(swarmandal("SWARMANDAL"))
add(jawari("VEENA", body=22, buzz=60, bloom=80, pick=60, pick_ratio=2.0, fb=5, decay=23, release=44, trn=12, warm=4, second=84))
add(jawari("RUDRA VEENA", body=16, buzz=58, bloom=82, pick=48, pick_ratio=2.0, fb=5, decay=19, release=38, trn=12, warm=6))
add(jawari("VICHITRA V", body=18, buzz=50, bloom=78, pick=40, pick_ratio=2.0, fb=4, decay=19, release=42, scoop=True, warm=6))

# Tanpura: long-ringing, strong jawari bloom, slow decay, soft pluck.
def tanpura(name, trn=12, bloom=92, decay=17):
    v = jawari(name, body=14, buzz=74, bloom=bloom, pick=44, pick_ratio=2.0, fb=6, bump=50, decay=decay,
               release=22, trn=trn, det=9, second=92)
    for o in v['ops']:                 # sustain fully; the drone is re-plucked by the pattern
        o['rs'] = 1
    return v
add(tanpura("TANPURA M", trn=12))
add(tanpura("TANPURA F", trn=19))

# Bowed: ALG 2 (op2 fb) saw-ish bow on op1, formant pair on op3/op4/op5/op6.
def bowed(name, attack=62, nasal=70, bow=82, vib=11, vib_speed=36, vib_delay=38, release=56, trn=24, det=9,
          formant=3.0, gamak=False):
    o1 = op(1, 99, **sus_env(attack, 45, 94, release), kvs=2, rs=1)
    o2 = op(1, bow, r=(attack + 8, 40, 30, release), l=(99, 88, 88, 0), kvs=3, rd=25)
    o3 = op(1, 88, **sus_env(attack - 4, 45, 90, release), det=det, kvs=2)
    o4 = op(formant, nasal, r=(attack, 40, 30, release), l=(99, 82, 82, 0), kvs=3, rd=35, lc=0, rc=0)
    o5 = op(1, 66, r=(attack + 10, 40, 30, release), l=(99, 75, 75, 0), kvs=2)
    o6 = op(5.0, 48, r=(99, 70, 40, 60), l=(80, 20, 0, 0), kvs=3)   # bow scratch on onset
    v = voice(name, 2, [o1, o2, o3, o4, o5, o6], fb=6, lfs=vib_speed, lfd=vib_delay, pmd=vib, pms=5,
              pr=(60, 99, 99, 99) if gamak else (99, 99, 99, 99), pl=(48, 50, 50, 50) if gamak else (50, 50, 50, 50),
              trn=trn)
    return v
add(bowed("SARANGI", attack=60, nasal=76, bow=84, vib=13, formant=4.0, gamak=True))
add(bowed("ESRAJ", attack=58, nasal=66, bow=78, vib=9, formant=3.0))
add(bowed("DILRUBA", attack=56, nasal=70, bow=80, vib=10, formant=3.0, trn=12))
add(bowed("C VIOLIN", attack=66, nasal=62, bow=84, vib=12, vib_speed=40, formant=2.0, gamak=True))

# Reeds: ALG 1 chain gives buzzy nasal spectrum; vibrato for shehnai.
def reed(name, buzz=86, nasal=78, attack=72, vib=8, vib_speed=38, vib_delay=30, release=62, trn=24, fb=7,
         formant=4.0, octave=0, det=8, noise=50):
    o1 = op(1, 99, **sus_env(attack, 40, 95, release), kvs=2)
    o2 = op(1, buzz, r=(attack + 10, 40, 30, release), l=(99, 90, 90, 0), kvs=3, rd=30)
    o3 = op(1 + octave, 84, **sus_env(attack - 2, 40, 92, release), det=det, kvs=2)
    o4 = op(formant, nasal, r=(attack, 40, 30, release), l=(99, 86, 86, 0), kvs=3, rd=40)
    o5 = op(1, 70, r=(attack, 40, 30, release), l=(99, 80, 80, 0), kvs=2)
    o6 = op(9.0, noise, r=(99, 60, 40, 60), l=(90, 40, 30, 0), kvs=2)
    return voice(name, 1, [o1, o2, o3, o4, o5, o6], fb=fb, lfs=vib_speed, lfd=vib_delay, pmd=vib, pms=5, trn=trn)
add(reed("SHEHNAI", buzz=88, nasal=82, vib=10, formant=5.0, trn=24))
add(reed("NADASWARAM", buzz=92, nasal=84, attack=78, vib=7, formant=4.0, noise=56))

def flute(name, breath=60, chiff=62, vib=7, vib_speed=34, vib_delay=45, attack=66, release=58, trn=24, octave_air=72,
          bright=50):
    o1 = op(1, 99, **sus_env(attack, 40, 94, release), kvs=2)
    o2 = op(1, bright, r=(attack, 40, 30, release), l=(99, 70, 65, 0), kvs=3)
    o3 = op(2, octave_air, **sus_env(attack - 4, 40, 85, release), det=9, kvs=2)
    o4 = op(11.0, breath, r=(attack, 50, 30, release), l=(99, 70, 60, 0), kvs=2)  # breath noise via fb
    o5 = op(3, chiff, r=(99, 80, 50, 60), l=(99, 10, 0, 0), kvs=4)
    o6 = op(13.0, breath, r=(attack, 50, 30, release), l=(99, 70, 60, 0), kvs=2)
    # ALG 7: 2->1, (4,5)->3 with 6->5 ; fb on op6 makes the high op noisy.
    return voice(name, 7, [o1, o2, o3, o4, o5, o6], fb=7, lfs=vib_speed, lfd=vib_delay, pmd=vib, pms=4, trn=trn)
add(flute("BANSURI"))
add(flute("BANSURI LOW", trn=12, breath=64, bright=44, vib=6))
add(flute("VENU", bright=56, chiff=70, breath=56, vib=9, vib_speed=40, trn=24))

def harmonium(name, reeds=2, bright=76, attack=84, release=70, det=9, trn=24, buzz_fb=5, vib=0):
    o1 = op(1, 99, **sus_env(attack, 40, 96, release), kvs=1)
    o2 = op(1, bright, r=(attack, 40, 30, release), l=(99, 90, 90, 0), kvs=2, rd=30)
    o3 = op(1, 92 if reeds >= 2 else 0, **sus_env(attack, 40, 96, release), det=det, kvs=1)
    o4 = op(1, bright - 4, r=(attack, 40, 30, release), l=(99, 90, 90, 0), det=det, kvs=2, rd=30)
    o5 = op(2 if reeds >= 3 else 0.5, 86 if reeds >= 3 else 80, **sus_env(attack, 40, 96, release), det=5, kvs=1)
    o6 = op(1, bright - 8, r=(attack, 40, 30, release), l=(99, 88, 88, 0), kvs=2, rd=30)
    return voice(name, 5, [o1, o2, o3, o4, o5, o6], fb=buzz_fb, lfs=30, lfd=0, pmd=vib, pms=2, trn=trn)
add(harmonium("HARMONIUM"))
add(harmonium("HARMONM 3R", reeds=3, bright=80, det=10, buzz_fb=6))
add(harmonium("HARMNM SOFT", reeds=2, bright=66, attack=76, buzz_fb=3))
add(harmonium("SHRUTI BOX", reeds=3, bright=70, attack=48, release=46, det=8, trn=12, buzz_fb=4))

def bell(name, ratios=(1, 3.5, 1, 2.76, 1, 5.4), decay=30, bright=70, drop=False, trn=24, det=10, release=40, alg=5,
         levels=(99, None, 90, None, 80, None)):
    ops = []
    for i, ratio in enumerate(ratios):
        carrier = i % 2 == 0
        if carrier:
            ops.append(op(ratio, levels[i], r=(99, 45, decay - i, release), l=(99, 88, 0, 0), det=det if i == 2 else 7,
                          kvs=2, rs=2))
        else:
            ops.append(op(ratio, bright - i * 2, r=(99, 55, decay + 6, release), l=(99, 50, 0, 0), kvs=4, rs=2, rd=30))
    return voice(name, alg, ops, fb=0, pr=(99, 50, 99, 99) if drop else (99, 99, 99, 99),
                 pl=(53, 50, 50, 50) if drop else (50, 50, 50, 50), trn=trn)
add(bell("JAL TARANG", ratios=(1, 1, 1, 2.0, 2.76, 4.07), decay=34, bright=60, drop=True, det=8))
add(jawari("MANDOLIN C", body=30, buzz=40, bloom=60, pick=76, pick_ratio=3.0, fb=3, bump=50, decay=30, det=12,
           second=94, warm=0))
add(bowed("GOTUVADYAM", attack=88, nasal=56, bow=70, vib=6, formant=2.0, release=48, gamak=True))
add(santoor("SANTOOR RL", roll=True))
assert len(LIB) == 32, len(LIB)

# ---------------------------------------------------------------------------
# BANK B: folk, devotional and percussion
add(jawari("EKTARA", body=34, buzz=62, bloom=70, pick=74, pick_ratio=2.0, fb=6, bump=53, decay=30, second=70, trn=24))
add(jawari("TUMBI", body=40, buzz=66, bloom=64, pick=82, pick_ratio=4.0, fb=6, bump=52, decay=34, second=66, trn=36))
add(jawari("DOTARA", body=30, buzz=56, bloom=66, pick=72, pick_ratio=3.0, fb=5, bump=51, decay=30, second=84))
add(jawari("RABAB", body=34, buzz=44, bloom=60, pick=80, pick_ratio=2.0, fb=3, bump=51, decay=33, second=82, warm=4, trn=12))
add(reed("PUNGI BEEN", buzz=90, nasal=86, attack=74, vib=14, vib_speed=44, vib_delay=10, formant=3.0, trn=24))
v = flute("ALGOZA", bright=58, chiff=66, breath=58, vib=5)
v['ops'][5 - 2] = op(1, 92, **sus_env(64, 40, 92, 58), det=12, kvs=2)  # op3 -> second pipe, unison detuned
add(v)
def morchang(name):
    o1 = op(1, 99, r=(99, 40, 28, 50), l=(99, 80, 0, 0), kvs=2)
    o2 = op(1, 88, r=(99, 30, 20, 50), l=(99, 70, 0, 0), kvs=3)
    o3 = op(1, 86, r=(99, 40, 28, 50), l=(99, 80, 0, 0), kvs=2)
    o4 = op(4.0, 78, r=(99, 20, 20, 50), l=(99, 40, 0, 0), kvs=3, ams=3)
    o5 = op(1, 70, r=(99, 40, 28, 50), l=(99, 70, 0, 0), kvs=2)
    o6 = op(7.0, 70, r=(99, 30, 20, 50), l=(99, 50, 0, 0), kvs=3, ams=3)
    return voice(name, 5, [o1, o2, o3, o4, o5, o6], fb=5, lfs=62, amd=40, lfw=0, trn=12)
add(morchang("MORCHANG"))
def shankh(name):
    o1 = op(1, 99, **sus_env(44, 30, 92, 40), kvs=1)
    o2 = op(1, 84, r=(40, 30, 30, 40), l=(99, 90, 88, 0), kvs=2)
    o3 = op(1, 90, **sus_env(46, 30, 90, 40), det=10, kvs=1)
    o4 = op(2, 76, r=(42, 30, 30, 40), l=(99, 88, 86, 0), kvs=2)
    o5 = op(3, 60, **sus_env(40, 30, 80, 40), kvs=1)
    o6 = op(7.0, 60, r=(50, 30, 30, 40), l=(99, 80, 70, 0), kvs=2)
    return voice(name, 5, [o1, o2, o3, o4, o5, o6], fb=6, pr=(40, 30, 99, 40), pl=(46, 50, 50, 48),
                 lfs=40, lfd=30, pmd=5, pms=4, trn=12)
add(shankh("SHANKH"))
add(bell("TEMPLE BELL", ratios=(1, 1.41, 1, 2.83, 1, 5.66), decay=24, bright=78, release=30, det=12, trn=24))
add(bell("GHUNGROO", ratios=(4.0, 7.13, 5.0, 11.7, 6.0, 13.3), decay=62, bright=90, release=55, det=14, trn=36,
         levels=(99, None, 94, None, 90, None)))
add(bell("MANJIRA", ratios=(1, 1.59, 1, 3.42, 2.0, 5.98), decay=36, bright=88, release=36, det=13, trn=48))
def drum(name, pitch_drop=0, ratios=(1, 1, 1, 1.5, 1, 2.3), decay=60, tail=30, body=40, bright=70, trn=12,
         noise=0, noise_ratio=9.0, fixed=None, release=50, alg=5, fb=0, ring=None):
    o = []
    for i, ratio in enumerate(ratios):
        carrier = i % 2 == 0
        if carrier:
            o.append(op(ratio, 99 - i * 3, r=(99, decay - i * 3, tail, release), l=(99, body, 0, 0), kvs=3, rs=2,
                        fixed=fixed[i] if fixed else None))
        else:
            o.append(op(ratio, bright - i * 2, r=(99, decay + 10, tail + 10, release), l=(99, 30, 0, 0), kvs=4, rs=2))
    if noise:
        o[5] = op(noise_ratio, noise, r=(99, 75, 40, 60), l=(99, 0, 0, 0), kvs=3)
    if ring is not None:
        o[0]['r'][2] = ring
    pr = (99, 60, 99, 99) if pitch_drop else (99, 99, 99, 99)
    pl = (50 + pitch_drop, 50, 50, 50) if pitch_drop else (50, 50, 50, 50)
    return voice(name, alg, o, fb=fb or (7 if noise else 0), pr=pr, pl=pl, trn=trn)
add(drum("KARTAL", ratios=(3.0, 5.1, 6.7, 9.3, 1.0, 13.0), decay=80, tail=50, body=20, bright=86, noise=70, trn=36))
add(drum("GHATAM", ratios=(1, 1.93, 1, 2.71, 2.0, 4.4), decay=62, tail=34, body=32, bright=66, trn=12, pitch_drop=1))
add(drum("MRIDANGAM", ratios=(1, 1, 1, 2.0, 2.0, 3.0), decay=50, tail=30, body=50, bright=72, trn=12, ring=26))
add(drum("TABLA NA", ratios=(1, 1, 2, 2.0, 3.0, 1.0), decay=48, tail=28, body=60, bright=74, trn=24, ring=24))
v = drum("BAYAN GHE", ratios=(1, 1, 1, 2.0, 0.5, 1), decay=44, tail=26, body=60, bright=50, trn=0)
v['pr'] = [99, 40, 99, 99]; v['pl'] = [45, 50, 50, 50]
add(v)
add(drum("DHOLAK", ratios=(1, 1.5, 1, 2.3, 2.0, 7.0), decay=58, tail=32, body=40, bright=70, trn=12, pitch_drop=2,
         noise=40, noise_ratio=7.0))
add(drum("DHOL", ratios=(1, 1.5, 0.5, 1.0, 1.0, 9.0), decay=56, tail=30, body=46, bright=74, trn=0, pitch_drop=3,
         noise=60))
add(drum("NAGADA", ratios=(1, 1.59, 0.5, 2.1, 1.0, 9.0), decay=46, tail=26, body=50, bright=66, trn=0, pitch_drop=2,
         noise=58))
add(drum("KANJIRA", ratios=(1, 1.5, 7.0, 11.3, 9.0, 13.1), decay=60, tail=36, body=40, bright=80, trn=24, pitch_drop=1,
         noise=66))
v = drum("DAMRU", ratios=(1, 1.4, 1, 2.2, 2.0, 9.0), decay=70, tail=44, body=30, bright=72, trn=24, noise=54)
v.update(lfs=82, amd=18, lfw=3)
for o in v['ops']: o['ams'] = 1 if o['ol'] > 90 else 0
add(v)
add(drum("CHIMTA", ratios=(5.0, 7.3, 6.1, 11.2, 9.0, 13.7), decay=58, tail=34, body=30, bright=88, noise=72, trn=36))
add(bell("GONG", ratios=(1, 1.37, 1, 2.13, 0.5, 3.66), decay=16, bright=80, release=20, det=12, trn=0))
add(bell("SINGING BWL", ratios=(1, 2.71, 1, 5.33, 2.0, 2.0), decay=14, bright=58, release=18, det=13, trn=12))
add(drum("KHOL", ratios=(1, 1, 1, 2.0, 0.5, 1.0), decay=52, tail=30, body=50, bright=70, trn=12, pitch_drop=2, ring=27))
add(drum("PAKHAWAJ", ratios=(1, 1, 0.5, 1.0, 2.0, 3.0), decay=48, tail=28, body=54, bright=70, trn=0, pitch_drop=1,
         ring=24))
v = drum("EDAKKA", ratios=(1, 1, 1, 2.0, 2.0, 3.0), decay=52, tail=30, body=52, bright=66, trn=12)
v.update(lfs=60, lfd=0, pmd=30, pms=6, lfw=4)   # pitch wobble from the squeezed lacing
add(v)
add(drum("CHENDA", ratios=(1, 1.7, 2.0, 3.3, 3.0, 9.0), decay=66, tail=38, body=36, bright=80, trn=12, noise=64))
add(drum("TAVIL", ratios=(1, 1.5, 1.0, 2.2, 2.0, 9.0), decay=58, tail=34, body=40, bright=78, trn=12, pitch_drop=2,
         noise=52))
add(drum("DHOLAK HI", ratios=(1, 1, 2.0, 2.0, 3.0, 8.0), decay=62, tail=36, body=34, bright=74, trn=36, noise=36,
         noise_ratio=8.0))
add(drum("DAF", ratios=(1, 1.5, 1.0, 9.1, 1.0, 13.0), decay=60, tail=34, body=40, bright=72, trn=12, pitch_drop=1,
         noise=60))
add(harmonium("BHAJAN HARM", reeds=3, bright=72, attack=80, release=60, det=9, trn=24, buzz_fb=5, vib=0))
assert len(LIB) == 64, len(LIB)

# ---------------------------------------------------------------------------
# BANK C: film, light music and fusion
def strings(name, attack=50, release=50, bright=72, vib=6, det=11, trn=24, solo=False):
    o1 = op(1, 99, **sus_env(attack, 40, 94, release), kvs=1)
    o2 = op(1, bright, r=(attack, 40, 30, release), l=(99, 86, 86, 0), kvs=2, rd=30)
    o3 = op(1, 94 if not solo else 0, **sus_env(attack - 2, 40, 94, release), det=det, kvs=1)
    o4 = op(1, bright - 2, r=(attack, 40, 30, release), l=(99, 86, 86, 0), det=det, kvs=2, rd=30)
    o5 = op(1, 92 if not solo else 0, **sus_env(attack - 4, 40, 94, release), det=14 - det, kvs=1)
    o6 = op(1, bright - 4, r=(attack, 40, 30, release), l=(99, 86, 86, 0), det=14 - det, kvs=2, rd=30)
    return voice(name, 5, [o1, o2, o3, o4, o5, o6], fb=5 if solo else 4, lfs=34, lfd=40, pmd=vib, pms=4, trn=trn)
add(strings("FILM STRNG", attack=46, release=48))
add(strings("STRINGS FST", attack=82, release=62, bright=76))
add(bowed("FILM VIOLN", attack=64, nasal=60, bow=82, vib=10, vib_speed=38, formant=2.0))
add(bowed("FILM CELLO", attack=58, nasal=58, bow=80, vib=8, vib_speed=34, formant=2.0, trn=12))
add(harmonium("ACCORDION", reeds=2, bright=82, attack=82, release=66, det=10, buzz_fb=6))
add(harmonium("MUSETTE", reeds=3, bright=80, attack=82, release=66, det=12, buzz_fb=6))
v = jawari("FILM MANDLN", body=30, buzz=40, bloom=58, pick=76, pick_ratio=3.0, fb=3, bump=50, decay=30, det=12, second=94)
v.update(lfs=74, amd=18, lfw=0)        # tremolo picking feel
for o in v['ops']: o['ams'] = 1 if o['ol'] >= 90 else 0
add(v)
def steel(name, slide=True):
    o1 = op(1, 99, r=(99, 40, 24, 34), l=(99, 92, 0, 0), kvs=2, rs=2)
    o2 = op(1, 72, r=(99, 40, 28, 40), l=(99, 70, 30, 0), kvs=3, rs=2)
    o3 = op(1, 92, r=(99, 40, 24, 34), l=(99, 92, 0, 0), det=10, kvs=2, rs=2)
    o4 = op(3.0, 60, r=(99, 60, 30, 40), l=(99, 40, 0, 0), kvs=3, rs=2)
    o5 = op(2, 72, r=(99, 40, 26, 40), l=(99, 80, 0, 0), kvs=2, rs=2)
    o6 = op(1, 66, r=(99, 50, 28, 40), l=(99, 60, 0, 0), kvs=3, rs=2)
    return voice(name, 5, [o1, o2, o3, o4, o5, o6], fb=3, pr=(99, 45, 99, 99), pl=(47, 50, 50, 50),
                 lfs=36, lfd=50, pmd=10, pms=5, trn=24)
add(steel("HAWAIIAN GT"))
v = reed("CLAVIOLINE", buzz=84, nasal=74, attack=86, vib=12, vib_speed=46, vib_delay=0, formant=3.0, trn=24, fb=6,
         noise=0)
add(v)
add(flute("FILM FLUTE", bright=46, chiff=56, breath=48, vib=6, trn=24))
add(reed("CLARINET", buzz=70, nasal=60, attack=70, vib=4, formant=3.0, fb=5, noise=40))
add(reed("CABARET SAX", buzz=86, nasal=76, attack=74, vib=8, formant=2.0, fb=6, noise=52, trn=12))
def brass(name, attack=70, bright=86, release=56, det=9, trn=24, section=False):
    o1 = op(1, 99, **sus_env(attack, 40, 92, release), kvs=2)
    o2 = op(1, bright, r=(attack - 10, 40, 30, release), l=(99, 86, 80, 0), kvs=4, rd=30)
    o3 = op(1, 92 if section else 0, **sus_env(attack, 40, 92, release), det=det, kvs=2)
    o4 = op(1, bright - 4, r=(attack - 10, 40, 30, release), l=(99, 86, 80, 0), det=det, kvs=4, rd=30)
    o5 = op(1, 90 if section else 0, **sus_env(attack, 40, 92, release), det=14 - det, kvs=2)
    o6 = op(1, bright - 6, r=(attack - 10, 40, 30, release), l=(99, 86, 80, 0), kvs=4, rd=30)
    return voice(name, 5, [o1, o2, o3, o4, o5, o6], fb=6, pr=(80, 99, 99, 99), pl=(48, 50, 50, 50),
                 lfs=36, lfd=50, pmd=4, pms=4, trn=trn)
add(brass("TRUMPET"))
add(brass("BRASS SECT", section=True, attack=72, det=8))
def epiano(name, bell_lvl=72, trem=0, trn=24):
    o1 = op(1, 99, r=(99, 30, 24, 40), l=(99, 80, 0, 0), kvs=3, rs=2)
    o2 = op(14.0, bell_lvl, r=(99, 70, 40, 50), l=(99, 0, 0, 0), kvs=5, rs=2, rd=40)
    o3 = op(1, 94, r=(99, 30, 24, 40), l=(99, 80, 0, 0), det=9, kvs=3, rs=2)
    o4 = op(1, 70, r=(99, 40, 30, 50), l=(99, 60, 0, 0), kvs=5, rs=2)
    o5 = op(1, 90, r=(99, 30, 24, 40), l=(99, 78, 0, 0), det=5, kvs=3, rs=2)
    o6 = op(1, 60, r=(99, 40, 30, 50), l=(99, 60, 0, 0), kvs=5, rs=2)
    v = voice(name, 5, [o1, o2, o3, o4, o5, o6], fb=0, trn=trn)
    if trem:
        v.update(lfs=50, amd=trem // 2, lfw=0)
        for o in v['ops']:
            if o['ol'] >= 90: o['ams'] = 1
    return v
add(epiano("GHAZAL EP"))
add(epiano("GHAZAL TREM", trem=40))
v = santoor("SANTOOR PAD", bright=70, decay=22)
v['ops'][5 - 4] = op(1, 84, **sus_env(40, 30, 85, 40), det=13, kvs=1)       # op5 sustained pad layer
v['ops'][5 - 5] = op(2, 60, r=(40, 30, 30, 40), l=(99, 80, 80, 0), kvs=1)
add(v)
add(jawari("SYNTH SITAR", buzz=86, bloom=90, pick=70, fb=7, decay=30, release=48, det=12))
add(jawari("ELEC SITAR", body=34, buzz=82, bloom=84, pick=80, pick_ratio=3.0, fb=7, bump=50, decay=32, det=8,
           second=80))
v = jawari("BULBULTRNG", body=36, buzz=60, bloom=72, pick=84, pick_ratio=4.0, fb=5, bump=52, decay=32, det=13,
           second=94, trn=24)
add(v)
def choir(name, vowel=2.0, attack=44, release=46, vib=6, trn=24):
    o1 = op(1, 99, **sus_env(attack, 40, 92, release), kvs=1)
    o2 = op(1, 60, r=(attack, 40, 30, release), l=(99, 80, 80, 0), kvs=2)
    o3 = op(vowel, 80, **sus_env(attack, 40, 90, release), det=10, kvs=1)
    o4 = op(1, 56, r=(attack, 40, 30, release), l=(99, 80, 80, 0), kvs=2)
    o5 = op(1, 92, **sus_env(attack - 2, 40, 92, release), det=4, kvs=1)
    o6 = op(3, 50, r=(attack, 40, 30, release), l=(99, 80, 80, 0), kvs=2)
    return voice(name, 5, [o1, o2, o3, o4, o5, o6], fb=0, lfs=32, lfd=30, pmd=vib, pms=4, trn=trn)
add(choir("AAH VOICE"))
add(choir("FILM CHOIR", vowel=3.0, attack=40, release=40, trn=12))
add(harmonium("QAWWALI HRM", reeds=3, bright=84, attack=86, release=72, det=11, buzz_fb=7))
def lead(name, buzz=86, fb=7, vib=8, attack=90, release=60, trn=24, formant=1.0, det=9):
    o1 = op(1, 99, **sus_env(attack, 40, 92, release), kvs=1)
    o2 = op(1, buzz, r=(attack, 40, 30, release), l=(99, 88, 86, 0), kvs=2)
    o3 = op(1, 94, **sus_env(attack, 40, 92, release), det=det, kvs=1)
    o4 = op(formant, buzz - 6, r=(attack, 40, 30, release), l=(99, 88, 86, 0), det=det, kvs=2)
    o5 = op(2, 70, **sus_env(attack, 40, 80, release), kvs=1)
    o6 = op(1, 60, r=(attack, 40, 30, release), l=(99, 80, 80, 0), kvs=2)
    return voice(name, 5, [o1, o2, o3, o4, o5, o6], fb=fb, lfs=40, lfd=36, pmd=vib, pms=5, trn=trn)
add(lead("BHANGRA LD", buzz=88, vib=6))
add(lead("FILMI LEAD", buzz=80, fb=6, vib=10, formant=2.0))
add(reed("TECHNO SHN", buzz=94, nasal=88, attack=94, vib=9, vib_speed=48, vib_delay=10, formant=5.0, fb=7, noise=0))
def bass80(name):
    o1 = op(0.5, 99, r=(99, 50, 30, 60), l=(99, 80, 70, 0), kvs=2)
    o2 = op(0.5, 82, r=(99, 60, 40, 60), l=(99, 60, 40, 0), kvs=4)
    o3 = op(0.5, 92, r=(99, 50, 30, 60), l=(99, 80, 70, 0), det=10, kvs=2)
    o4 = op(1.0, 76, r=(99, 70, 40, 60), l=(99, 40, 30, 0), kvs=4)
    o5 = op(1, 0); o6 = op(1, 0)
    return voice(name, 5, [o1, o2, o3, o4, o5, o6], fb=5, trn=24)
add(bass80("DISCO BASS"))
add(strings("FUSION PAD", attack=46, release=40, bright=62, vib=4, det=13))
v = tanpura("RAGA PAD", trn=12, bloom=88, decay=22)
for o in v['ops']:
    o['r'][0] = 50; o['l'][2] = max(o['l'][1] - 10, 50) if o['ol'] else 0; o['r'][3] = 36
add(v)
add(bell("FILM BELLS", ratios=(1, 3.5, 2, 7.0, 4, 1.0), decay=34, bright=60, release=42, det=8, trn=36))
v = bell("VIBRAPHONE", ratios=(1, 4.0, 1, 10.0, 4.0, 1.0), decay=32, bright=52, release=40, det=7, trn=24)
v.update(lfs=40, amd=14, lfw=0)
for o in v['ops']: o['ams'] = 1 if o['ol'] >= 90 else 0
add(v)
add(tanpura("SYN TANPURA", trn=12, bloom=96, decay=19))
assert len(LIB) == 96, len(LIB)

# Bank D: two stock M-VAVE voices, then 28 octave versions built at startup by
# app/fm_factory.c from banks A-C (no extra Flash). The FM1 flash is full: M-VAVE's
# own V14 image leaves under 200 bytes, so these replace 28 stock voices.
STOCK_PICKS = ['PIANO 1']
VARIANTS = [(n, -12) for n in ['SITAR', 'SAROD', 'SANTOOR', 'SARANGI', 'SHEHNAI', 'DILRUBA', 'HARMONIUM', 'ESRAJ',
                               'PUNGI BEEN', 'CLAVIOLINE', 'HAWAIIAN G', 'FILM STRNG', 'FILM FLUTE', 'BULBULTRNG', 'VEENA']] + \
           [(n, 12) for n in ['C VIOLIN', 'SWARMANDAL', 'JAL TARANG', 'BANSURI', 'VENU', 'SITAR', 'MANDOLIN C',
                              'TEMPLE BEL', 'FILM BELLS', 'ALGOZA', 'SHEHNAI', 'HARMONIUM', 'TUMBI', 'GHUNGROO', 'SARANGI', 'SAROD']]
assert len(VARIANTS) == 31
# Weak FM voices replaced in place by octave versions (no Flash): slot name -> (source, transpose).
INPLACE = {'SANTOOR RL': ('SANTOOR', 12), 'DAMRU': ('MRIDANGAM', 12), 'CHENDA': ('DHOL', 12),
           'CHIMTA': ('MANJIRA', -12), 'KANJIRA': ('TABLA NA', 12), 'DHOLAK HI': ('DHOLAK', 12),
           'TANPURA F': ('TANPURA M', 7), 'BANSURI LO': ('BANSURI', -12)}
