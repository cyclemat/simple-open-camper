# Rohpakete am Sync-Wort 0x180227B9 ausrichten und als Bytes danach ausgeben
# Aufruf: python align.py <log> [anzahl_bytes]
import sys, collections
SYNC = '{:032b}'.format(0x180227B9)
nb = int(sys.argv[2]) if len(sys.argv) > 2 else 24
frames = []
for l in open(sys.argv[1], encoding='utf-8'):
    if not l.startswith('P '): continue
    p = l.split(); h = p[5]
    bits = ''.join('{:04b}'.format(int(c, 16)) for c in h)
    i = bits.find(SYNC)
    if i < 0: continue
    rest = bits[i + 32:]
    n = len(rest) // 8
    by = bytes(int(rest[k*8:k*8+8], 2) for k in range(min(n, nb)))
    frames.append((int(p[1]), int(p[4]), by))
print('# %d ausgerichtete Pakete' % len(frames))
for t, r, by in frames:
    print(t, r, by.hex(' ').upper())
