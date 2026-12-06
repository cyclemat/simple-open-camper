# iPhone und iPad

### 🍏 Live-Ansicht als „App“ auf dem iPhone *(ab 0.2.29, Beta)*

Für das iPhone gibt es (noch) keine App im App Store. Die [Live-Ansicht](Live-Ansicht) lässt sich aber wie eine App auf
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

### 🌍 Von unterwegs (Tailscale)

- Auf dem iPhone die kostenlose App **Tailscale** aus dem App Store installieren und mit demselben Konto anmelden wie
  das Panel (siehe [Tailscale](Tailscale)) – oder einen Router mit Tailscale im Camper nutzen.
- In Safari dann **`http://<name-im-tailnet>/live`** (bzw. die 100.x-Adresse) öffnen und wie oben auf den
  Home-Bildschirm legen. Am einfachsten ein zweites Symbol, z. B. „S.O.C. unterwegs“, neben dem fürs WLAN.
- Tailscale muss auf dem iPhone eingeschaltet sein (VPN-Symbol oben), sonst ist das Panel von unterwegs nicht
  erreichbar.

### 📱 Und eine richtige iPhone-App?

Eine App wie unter Android ist in Arbeit. Für den App Store braucht es ein Apple-Entwicklerkonto (99 € im Jahr) und
einen Mac zum Bauen. Ohne Konto kann jeder mit Mac die App selbst mit Xcode aufs eigene iPhone bringen (muss dann alle
7 Tage neu aufgespielt werden). Bis dahin ist der Home-Bildschirm-Weg oben die einfachste Lösung.

---

← Zurück zu [Live-Ansicht](Live-Ansicht) · [App (Android)](App)
