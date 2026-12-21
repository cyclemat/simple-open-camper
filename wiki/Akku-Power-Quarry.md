# 🔋 Power Quarry / Shentec

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *getestet am VB037 (2026-11-13) und an einem CREABEST-Akku (Nutzer), andere Modelle Beta* · Anbindung: Bluetooth, Verbindung ohne Kopplung

## Erkennung

- Wie die App: Herstellerdaten „CBT^“ (Version > 1, 2 = ASCII-Protokoll), sonst Name mit Produktcode (10 Zeichen) oder Name beginnt mit „VB“/„CBT“. Kapazität und Zellenzahl kennt das Panel je Modell (VB001 … VB107, CBT001).
- **CREABEST**-Lithium-Akkus werden als „Power Quarry / Shentec“ gefunden – von einem Nutzer getestet.

## Einrichten

- Suchen, antippen – keine Kopplung.

## Angezeigte Werte

- Ladezustand, Spannung, Strom, Temperatur, Zyklen, Zellspannungen. Nur Messwerte, keine Einstellungen.

## Besonderheiten

- Spannung/Strom alle 20 s, Ladezustand und Seltenes jede Minute.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- Schreiben `FFE5`/`FFE9` (ohne Antwort, 20-Byte-Stücke, 30 ms Abstand), Empfang `FFE0`/`FFE4` (Notify).
- Binär: `AA 55 CMD LEN DATA SUM 0A 0D`, SUM = (CMD + LEN + DATA) & 0xFF – der Akku antwortet mit `0D 0A` am Ende.
- ASCII: `~` … `\r`, mit Prüfsumme und Länge.

## Quellen

- Eigene Analyse der App „Power Quarry“ 3.5.2 / own analysis of the app
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
