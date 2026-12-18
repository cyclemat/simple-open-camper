import sys, re
rows=[]
for l in open(sys.argv[1],encoding='utf-8'):
    if not l.startswith('S '): continue
    p=l.split(); t=int(p[1]); hits=[tuple(map(int,x.split(':'))) for x in p[2:]]
    f,r=max(hits,key=lambda h:h[1]); rows.append((t,f,r))
# Folgen gleicher Kanaele zusammenfassen
segs=[]
for t,f,r in rows:
    if segs and segs[-1][1]==f and t-segs[-1][3]<40: segs[-1][3]=t; segs[-1][2]+=1
    else: segs.append([t,f,1,t])
t0=rows[0][0]
print('Treffer',len(rows),'Abschnitte',len(segs))
prev=None
out=[]
for s in segs:
    if s[2]<3: continue
    gap = s[0]-prev if prev else 0
    out.append('%6d +%4d %d (%d ms, %d)'%(s[0]-t0, gap, s[1], s[3]-s[0], s[2]))
    prev=s[0]
print('\n'.join(out[:80]))
print('...'); print('\n'.join(out[-15:]))
