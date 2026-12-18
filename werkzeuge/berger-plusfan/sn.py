# Hilfsprogramm: Befehle an den Sniffer schicken und Ausgabe mitlesen
# Aufruf: python sn.py <COM> <Sekunden> [Befehl ...]
import serial, time, sys
port, dauer, cmds = sys.argv[1], float(sys.argv[2]), sys.argv[3:]
s = serial.Serial(); s.port = port; s.baudrate = 115200; s.timeout = 0.1
s.dtr = True; s.rts = False   # TinyUSB-CDC gibt erst bei DTR aus (kein Neustart beim nRF52)
s.open(); time.sleep(0.5)
for c in cmds:
    s.write((c + '\n').encode()); time.sleep(0.3)
end = time.time() + dauer; buf = b''
while time.time() < end:
    buf += s.read(4096)
s.write(b'stop\n'); time.sleep(0.2); s.close()
sys.stdout.write(buf.decode('utf-8', 'replace'))
