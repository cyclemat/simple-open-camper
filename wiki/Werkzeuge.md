# Werkzeuge

Kleine Hilfen rund um das Panel. Die Programme liegen im Projekt im Ordner `tools/` und brauchen Python 3.

## 📸 Bildschirmfoto (Screenshot)

Zeigt genau das Bild, das das Panel gerade darstellt – praktisch für Fehlermeldungen auf GitHub oder für Anleitungen.
Geht ab Firmware **0.2.30** auf allen Panels mit Bildspeicher (Waveshare, CrowPanel S3 und P4). Nicht auf dem runden
CrowPanel 1,46" und dem Freenove 2,8" – die haben ein SPI-Display ohne Bildspeicher.

### Im Browser (ohne Kabel)

Weboberfläche → **Einstellungen → Info** → ganz unten **„Bildschirmfoto herunterladen“**. Der Browser speichert eine
BMP-Datei wie jede andere Datei (meist im Ordner „Downloads“).

### Über USB: `tools/screenshot.py`

Für Panels ohne WLAN-Verbindung oder wenn die Weboberfläche nicht geht.

1. Panel mit dem USB-Kabel, über das auch geflasht wird, an den PC anschließen.
2. Einmalig pyserial installieren: `pip install pyserial` (oder das Python von PlatformIO nehmen:
   `~/.platformio/penv/Scripts/python.exe` unter Windows, `~/.platformio/penv/bin/python` unter macOS/Linux).
3. Starten: `python tools/screenshot.py`
4. Das Programm sucht die seriellen Schnittstellen und zeigt sie mit Nummer an (ESP32-typische sind markiert, z. B.
   `[Espressif]` oder `[CH34x]`). Nummer eintippen, Enter – oder nur Enter für die erste.

Das Bild landet als **PNG im Bilder-Ordner** des angemeldeten Benutzers, Name `soc-screenshot-JJJJMMTT-HHMMSS.png`:

| System | Ordner |
|---|---|
| Windows | „Bilder“ des Benutzers (auch wenn er verschoben ist, z. B. nach OneDrive) |
| macOS | `~/Pictures` („Bilder“ im Finder) |
| Linux | der Bilder-Ordner des Benutzers (`xdg-user-dir PICTURES`, sonst `~/Bilder` bzw. `~/Pictures`) |

Gibt es den Ordner nicht, fragt das Programm, wohin es speichern soll.

Weitere Aufrufe:

```
python tools/screenshot.py COM12              # bestimmter Port, ohne Auswahl
python tools/screenshot.py COM12 bild.png     # bestimmte Datei
```

**Hinweise**
- Der Port darf nicht gleichzeitig offen sein (z. B. im Serial Monitor von VS Code) – vorher schließen.
- Das Panel startet beim Öffnen des Ports nicht neu (das Programm lässt DTR/RTS aus).
- Über den eingebauten USB-Anschluss (Waveshare 7B, P4) dauert es ein bis zwei Sekunden. Panels mit USB-Seriell-Wandler
  (115200 Baud) brauchen je nach Bild 10 bis 60 Sekunden – das Programm zeigt den Fortschritt.
- Meldet es „Daten gestört“, kam eine Log-Meldung dazwischen: einfach noch einmal starten.
- Das Foto zeigt den Bildspeicher. Ist der Screenshot sauber, das Display aber gestört, liegt es an der Übertragung zum
  Display (Timing) – siehe `lcd` in der [Fehlersuche](Fehlersuche).

## ⚡ Flasher

- **[Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/)** – Firmware im Browser aufspielen (Chrome
  oder Edge), siehe [Installation](Installation).
- **Lokaler Flasher** ohne Internet: `python tools/flasher.py` (oder Doppelklick auf `flasher.bat` im Projektordner)
  startet denselben Flasher auf dem eigenen Rechner.

## 🔎 SOC BT-Check (Android-App)

Liest ein Bluetooth-Gerät aus, erkennt bekannte Akku-Typen und erstellt einen Bericht zum Teilen – eigene Seite:
[SOC BT-Check](BT-Check). *(Beta)*

## 🖥 Serielle Konsole

Befehle wie `debug`, `log an` oder `screenshot` über ein Terminal mit 115200 Baud – alle Befehle in der
[Fehlersuche](Fehlersuche#-fehler-finden-und-melden).
