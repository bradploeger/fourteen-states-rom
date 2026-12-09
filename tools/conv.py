# Converts PNG art into SNES 4bpp/2bpp tiles, tile maps and BGR555 palettes.
import struct,sys
from PIL import Image
def c5(p): return (p[0]>>3,p[1]>>3,p[2]>>3)
def bgr(c): return c[0]|c[1]<<5|c[2]<<10
def planar(idx,bpp):
    o=bytearray()
    for pl in range(0,bpp,2):
        for y in range(8):
            a=b=0
            for x in range(8):
                v=idx[y*8+x];a|=((v>>pl)&1)<<(7-x);b|=((v>>(pl+1))&1)<<(7-x)
            o+=bytes((a,b))
    return bytes(o)
def tiles_of(img):
    w,h=img.size;px=img.load();T=[]
    for ty in range(h//8):
        for tx in range(w//8):
            t=[None if px[tx*8+x,ty*8+y][3]<128 else c5(px[tx*8+x,ty*8+y]) for y in range(8) for x in range(8)];T.append(t)
    return T
def assign(T,budget):
    """palette sets for tiles; merge closest colors until it fits"""
    remap={}
    while True:
        R=lambda c:remap.get(c,c)
        sets=[frozenset(R(c) for c in t if c is not None) for t in T]
        pals=[]
        ok=True
        for s in sorted(set(sets),key=len,reverse=True):
            best=None
            for i,p in enumerate(pals):
                u=p|s
                if len(u)<=15 and (best is None or len(u-p)<best[1]): best=(i,len(u-p))
            if best: pals[best[0]]|=s
            elif len(pals)<budget: pals.append(set(s))
            else: ok=False;break
        if ok: return pals,R
        allc=sorted({R(c) for t in T for c in t if c is not None})
        best=None
        for i in range(len(allc)):
            for j in range(i+1,len(allc)):
                d=sum((allc[i][k]-allc[j][k])**2 for k in range(3))
                if best is None or d<best[0]: best=(d,allc[i],allc[j])
        _,a,b=best
        for k,v in list(remap.items()):
            if v==b: remap[k]=a
        remap[b]=a
def bg(img,pal_slots,bpp=4,mapw=None,prio=0,base_pal_index=None,first_blank=True):
    img=img.convert('RGBA');T=tiles_of(img);pals,R=assign(T,len(pal_slots))
    pals=[sorted(p) for p in pals];tiles=[bytes(32 if bpp==4 else 16)] if first_blank else [];seen={}
    if first_blank: seen[tiles[0]]=(0,0,0)
    w=img.size[0]//8;mapw=mapw or w;entries={}
    for n,t in enumerate(T):
        cs={R(c) for c in t if c is not None}
        pi=next(i for i,p in enumerate(pals) if cs<=set(p))
        idx=[0 if c is None else pals[pi].index(R(c))+1 for c in t]
        def fl(ix,h,v): return [ix[(7-y if v else y)*8+(7-x if h else x)] for y in range(8) for x in range(8)]
        e=None
        for h in(0,1):
            for v in(0,1):
                d=planar(fl(idx,h,v),bpp)
                if d in seen and e is None: e=(seen[d][0],h,v)
        if e is None:
            d=planar(idx,bpp);seen[d]=(len(tiles),0,0);tiles.append(d);e=(len(tiles)-1,0,0)
        tx,ty=n%w,n//w
        if not any(t) and first_blank and all(c is None for c in t): e=(0,0,0)
        entries[(tx,ty)]=e[0]|(pal_slots[pi]<<10)|(prio<<13)|(e[1]<<14)|(e[2]<<15)
    pal=bytearray()
    for i in range(len(pal_slots)):
        p=pals[i] if i<len(pals) else []
        cols=[(0,0,0)]+list(p)+[(0,0,0)]*(15-len(p))
        pal+=b''.join(struct.pack('<H',bgr(c)) for c in cols[:(16 if bpp==4 else 4)])
    return b''.join(tiles),entries,bytes(pal),len(tiles)
def mapbytes(entries,w32,h32=32):
    # w32: map width in tiles (32 or 64); 64 wide = two 32x32 screens
    out=[0]*(w32*32)
    for (tx,ty),v in entries.items():
        if ty>=32: continue
        out[(tx//32)*1024+ty*32+tx%32]=v
    return b''.join(struct.pack('<H',v) for v in out)
