# Alle Datenraten x Adressmuster auf einer Frequenz durchprobieren, starke Pakete zaehlen
# Aufruf: python probe.py <COM> <MHz> <Sekunden je Versuch> <min dBm> > probe.log
import serial, time, sys
port, mhz, sek, mind = sys.argv[1], sys.argv[2], float(sys.argv[3]), int(sys.argv[4])
s = serial.Serial(); s.port = port; s.baudrate = 115200; s.timeout = 0.05
s.dtr = True; s.rts = False
s.open(); time.sleep(0.5); s.read(100000)
def cmd(c):
    s.write((c + '\n').encode()); time.sleep(0.15)
cmd('rssi %d' % mind)
cmd('len 32')
for rate in ('2', '1', '250'):
    for pr in range(8):
        cmd('stop'); s.read(100000)
        cmd('preset %d' % pr)
        cmd('sniff %s %s' % (mhz, rate))
        end = time.time() + sek; buf = b''
        while time.time() < end:
            buf += s.read(65536)
        pk = [l for l in buf.decode('utf-8', 'replace').splitlines() if l.startswith('P ')]
        print('=== Rate %s Preset %d: %d Pakete' % (rate, pr, len(pk)))
        for l in pk[:6]:
            print(l)
        sys.stdout.flush()
cmd('stop'); s.close()
