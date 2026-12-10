"""DX7 VMEM helpers: SDK factory bank LZ codec, pack/unpack of 128-byte voices."""
import re
def lz_decode(packed):
    out=[];i=0
    while i<len(packed):
        t=packed[i];i+=1
        if t<128: out.append(t)
        else:
            low=packed[i];i+=1;dist=low&127
            if low&128: dist|=packed[i]<<7;i+=1
            for _ in range(t-128+3): out.append(out[-dist])
    return bytes(out)
def lz_encode(data, window=16383):
    data=bytes(data);out=[];i=0;n=len(data)
    while i<n:
        best_len=0;best_d=0
        lo=max(0,i-window)
        for j in range(lo,i):
            l=0
            while l<130 and i+l<n and data[j+l]==data[i+l]: l+=1
            if l>best_len or (l==best_len and l and i-j<best_d): best_len=l;best_d=i-j
        if best_len>=3:
            out.append(128+best_len-3)
            if best_d<128: out.append(best_d)
            else: out.append((best_d&127)|128); out.append(best_d>>7)
            i+=best_len
        else:
            assert data[i]<128; out.append(data[i]); i+=1
    assert lz_decode(out)==data
    return out
def read_inc(path):
    s=open(path).read(); body=s[s.index('{')+1:s.rindex('}')]
    return [int(x) for x in re.findall(r'\d+',body)]
def unpack(v):
    ops=[]
    for o in range(6):
        b=v[o*17:(o+1)*17]
        ops.append(dict(r=list(b[0:4]),l=list(b[4:8]),bp=b[8],ld=b[9],rd=b[10],lc=b[11]&3,rc=(b[11]>>2)&3,
            rs=b[12]&7,det=b[12]>>3,ams=b[13]&3,kvs=b[13]>>2,ol=b[14],mode=b[15]&1,coarse=b[15]>>1,fine=b[16]))
    g=v[102:]
    return dict(ops=ops,pr=list(g[0:4]),pl=list(g[4:8]),alg=g[8],fb=g[9]&7,oks=(g[9]>>3)&1,lfs=g[10],lfd=g[11],
        pmd=g[12],amd=g[13],lks=g[14]&1,lfw=(g[14]>>1)&7,pms=g[14]>>4,trn=g[15],name=bytes(g[16:26]).decode('ascii','replace'))
def pack(p):
    v=[]
    for o in p['ops']:
        v+=o['r']+o['l']+[o['bp'],o['ld'],o['rd'],(o['rc']<<2)|o['lc'],(o['det']<<3)|o['rs'],(o['kvs']<<2)|o['ams'],o['ol'],(o['coarse']<<1)|o['mode'],o['fine']]
    nm=p['name'][:10].ljust(10)
    v+=p['pr']+p['pl']+[p['alg'],(p['oks']<<3)|p['fb'],p['lfs'],p['lfd'],p['pmd'],p['amd'],(p['pms']<<4)|(p['lfw']<<1)|p['lks'],p['trn']]+[ord(c) for c in nm]
    assert len(v)==128 and all(0<=x<128 for x in v), (p['name'], [x for x in v if not 0<=x<128])
    return v
