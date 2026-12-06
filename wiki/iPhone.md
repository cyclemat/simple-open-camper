# iPhone und iPad

### 📲 App „S.O.C. Live“ für iPhone und iPad *(Beta)*

Das Panel aufs iPhone und iPad – wie die [Android-App](App): Kacheln genau so, wie das Panel sie berechnet,
antippen schaltet, lange drücken öffnet die Regler. **Tailscale ist eingebaut** (für unterwegs, ohne Tailscale-App).

<p align="center"><a href="https://github.com/cyclemat/soc-live-ios/releases"><b>📲 App herunterladen (.ipa)</b></a> ·
<a href="https://github.com/cyclemat/soc-live-ios/blob/main/docs/Anleitung-Xcode.md"><b>📖 Anleitung</b></a> ·
<a href="https://github.com/cyclemat/soc-live-ios"><b>💻 Quellcode</b></a></p>

> 🏪 **Noch nicht im App Store bzw. bei Google Play:** Das Veröffentlichen in den Stores kostet Geld (bei Apple
> 99 € im Jahr). Wir sind mit einem Partner dabei, die Apps dorthin zu bringen. Bis dahin gibt es sie hier zum
> Herunterladen.

- **Live-Ansicht** aller Seiten und Kacheln, quer wie am Panel oder hochkant zum Scrollen; iPhone und iPad.
- **Heizung, Victron-Übersicht, Wasserwaage** als ganze Seiten (Firmware ab 0.2.29).
- Zugangspasswort sicher im **Schlüsselbund**, keine Cloud, kein Konto, keine Werbung.
- **Bildschirm anlassen** und **Vollbild** – gut für ein fest eingebautes iPad.
- **Einrichtung** öffnen: mit zwei Fingern eine Sekunde auf den Bildschirm drücken.

**Installieren** (iOS 16 oder neuer):

- **Ohne Mac (am einfachsten):** unter [Releases](https://github.com/cyclemat/soc-live-ios/releases) die neueste `SOCLive-….ipa` laden und mit
  **Sideloadly** oder **AltStore** (Windows oder Mac) und der eigenen, kostenlosen Apple-ID aufs iPhone spielen –
  [Anleitung, Weg B](https://github.com/cyclemat/soc-live-ios/blob/main/docs/Anleitung-Xcode.md#weg-b-ohne-mac--fertige-app-mit-sideloadly-oder-altstore).
- **Mit Mac:** selbst mit Xcode bauen – [Anleitung, Weg A](https://github.com/cyclemat/soc-live-ios/blob/main/docs/Anleitung-Xcode.md).
- ⚠️ Mit kostenloser Apple-ID läuft die App **7 Tage**, dann neu aufspielen (Einstellungen und Passwort bleiben).
  AltStore kann das automatisch erneuern. Ohne diese Grenze geht es erst über TestFlight bzw. den App Store.

Danach die Adresse des Panels eintragen (am Panel unter **Einstellungen → Netzwerk**, im Panel-WLAN `192.168.4.1`),
den Zugriff aufs lokale Netzwerk erlauben und das Zugangspasswort eingeben. Fragen und Rückmeldungen gern im
[Discord](https://discord.gg/wvPvU5Mc6G).

### 🍏 Ganz ohne App: Live-Ansicht auf dem Home-Bildschirm *(ab 0.2.29, Beta)*

Wer nichts aufspielen will: Die [Live-Ansicht](Live-Ansicht) lässt sich auch wie eine App auf
den Home-Bildschirm legen – mit eigenem Symbol, ohne Adressleiste, quer gehalten über den ganzen Bildschirm. Das geht
ohne Mac und ohne Apple-Entwicklerkonto.

**So geht’s:**

1. iPhone ins selbe WLAN wie das Panel (oder unterwegs über Tailscale, siehe unten).
2. **Safari** öffnen und **`http://<panel>/live`** eingeben – `<panel>` ist die IP-Adresse des Panels (steht am Panel
   unter **Einstellungen → Netzwerk**) oder der Netzwerkname.
3. Mit dem **Zugangspasswort** anmelden.
4. Unten auf **Teilen** (Quadrat mit Pfeil) → **„Zum Home-Bildschirm“** → Name bleibt **„S.O.C. Live“** →
   **Hinzufügen**.
5. Das Symbol mit dem Wohnwagen liegt jetzt auf dem Home-Bildschirm und startet direkt die Live-Ansicht.

**Gut zu wissen:**

- Die „App“ vom Home-Bildschirm hat ihren **eigenen Speicher** – beim ersten Öffnen dort noch einmal anmelden.
- Die Anmeldung gilt, bis das Panel neu startet oder sich mehr als vier Geräte angemeldet haben. Danach einfach wieder
  das Passwort eingeben.
- Das Symbol braucht die Firmware **ab 0.2.29**. Mit älterer Firmware klappt es auch, dann zeigt das iPhone statt des
  Wohnwagens ein Bildschirmfoto bzw. einen Buchstaben.
- Bedienung wie im Browser: **Antippen schaltet**, **lange drücken** öffnet Helligkeit bzw. Ein/Aus; Heizung,
  Victron-Übersicht und Füllstände öffnen sich als ganze Seite.
- Ändert sich am Panel etwas (Kacheln, Seiten, Hintergründe), zeigt die „App“ den neuen Stand von allein. Nach einem
  Firmware-Update lädt sie die Seite einmal neu.
- Android geht genauso (Chrome → Menü → **„Zum Startbildschirm hinzufügen“**), dort gibt es aber auch die richtige
  [App „S.O.C. Live“](App) mit eingebautem Tailscale.

### 🌍 Home-Bildschirm von unterwegs (Tailscale)

Die App oben hat Tailscale eingebaut. Für den Home-Bildschirm-Weg:

- Auf dem iPhone die kostenlose App **Tailscale** aus dem App Store installieren und mit demselben Konto anmelden wie
  das Panel (siehe [Tailscale](Tailscale)) – oder einen Router mit Tailscale im Camper nutzen.
- In Safari dann **`http://<name-im-tailnet>/live`** (bzw. die 100.x-Adresse) öffnen und wie oben auf den
  Home-Bildschirm legen. Am einfachsten ein zweites Symbol, z. B. „S.O.C. unterwegs“, neben dem fürs WLAN.
- Tailscale muss auf dem iPhone eingeschaltet sein (VPN-Symbol oben), sonst ist das Panel von unterwegs nicht
  erreichbar.

---

← Zurück zu [Live-Ansicht](Live-Ansicht) · [App (Android)](App)
