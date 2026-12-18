import serial, time, sys
port = sys.argv[1]
bits = bin(int('55555180227B974902B085', 16))[2:].zfill(22*4)
cands = []
for k in range(0, 24):
    w = bits[k:k+32]
    if len(w) == 32: cands.append('%08X' % int(w, 2))
cands = list(dict.fromkeys(cands))
s = serial.Serial(); s.port = port; s.baudrate = 115200; s.timeout = 0.05; s.dtr = True; s.rts = False
s.open(); time.sleep(0.5); s.read(100000)
def cmd(c): s.write((c+'\n').encode()); time.sleep(0.15)
cmd('rssi -50'); cmd('len 32')
for a in cands:
    for e in ('big', 'little'):
        cmd('stop'); s.read(100000)
        cmd('addr %s %s' % (a, e)); cmd('sniff 2440 2')
        end = time.time() + 2.2; buf = b''
        while time.time() < end: buf += s.read(65536)
        pk = [l for l in buf.decode('utf-8','replace').splitlines() if l.startswith('P ')]
        print('%s %-6s %3d %s' % (a, e, len(pk), pk[0].split()[5][:40] if pk else '')); sys.stdout.flush()
cmd('stop'); s.close()
