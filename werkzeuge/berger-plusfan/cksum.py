import glob, itertools
SYNC='{:032b}'.format(0x180227B9)
frames=[]
for f in glob.glob('tasten/*.log'):
    for l in open(f,encoding='utf-8'):
        if not l.startswith('P '): continue
        h=l.split()[5]; bits=''.join('{:04b}'.format(int(c,16)) for c in h); i=bits.find(SYNC)
        if i<0: continue
        r=bits[i+32:]; n=len(r)//8
        b=[int(r[k*8:k*8+8],2) for k in range(n)]
        if len(b)>=38: frames.append(b)
print(len(frames),'Pakete')
X=35
def crc8(data,poly,init):
    c=init
    for d in data:
        c^=d
        for _ in range(8): c=((c<<1)^poly)&0xFF if c&0x80 else (c<<1)&0xFF
    return c
hits=[]
for a in range(0,35):
    for e in range(a+1,36):
        if a<=X<e: continue
        rng=lambda b: b[a:e]
        tests={'sum':lambda b:sum(rng(b))&0xFF,'xor':lambda b:__import__('functools').reduce(lambda x,y:x^y,rng(b),0),
               'negsum':lambda b:(-sum(rng(b)))&0xFF,'notsum':lambda b:(~sum(rng(b)))&0xFF}
        for nm,fn in tests.items():
            diffs=set((b[X]-fn(b))&0xFF for b in frames)
            if len(diffs)==1: hits.append((nm,a,e,'+%02X'%diffs.pop()))
            xd=set(b[X]^fn(b) for b in frames)
            if len(xd)==1: hits.append((nm,a,e,'^%02X'%xd.pop()))
print(hits[:20])
