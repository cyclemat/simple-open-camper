# Truma LIN capture (decoding the Aventa)

*(from 0.2.41, beta – not tested on a bus yet. We are looking for testers with a **Truma Aventa + CP Plus**!)*

### 🔍 What is this about?

On the CP Plus the panel already talks to the Aventa, but only **through the CP Plus**: the panel registers as an
"iNet Box" and gives the CP Plus commands. Nobody knows yet what the CP Plus then says **to the Aventa**.

```
            ┌── iNet Box / panel   (language iNet ↔ CP Plus: known)
CP Plus ────┼── Combi              (language CP Plus ↔ Combi: known)
 (master)   └── Aventa             (language CP Plus ↔ Aventa: UNKNOWN)
```

All Truma devices share the same cable (TIN bus = LIN). The panel hears **every** conversation there, including the
one between CP Plus and Aventa. The **capture assistant** guides you step by step through the Aventa settings on the
CP Plus. After each step you can see which bytes changed on the bus. That way we decode the Aventa's language without
manufacturer documents. This is exactly how the Combi language behind [Combi direct](EN-Truma-Combi-Direct) was
found.

### 🎯 What it brings

- **Aventa without a CP Plus:** once we know the language, the panel can also control the Aventa in
  [Combi direct](EN-Truma-Combi-Direct), **without any CP Plus**: heater and air conditioner in one mode.
- **One mode for everything:** in the long run "CP Plus (iNet Box)" and "Combi direct" become one mode that detects
  by itself what is on the bus.
- **More functions:** with the language we also see what the Aventa reports back (e.g. states and errors) and can
  show it on the panel.
- **Other devices too:** the capture works with everything on the Truma bus (e.g. Saphir, Combi D, accessories).

### 🧰 What you need

- A panel with **Truma CP Plus on the LIN bus**, set up as described in
  [Truma CP Plus on the LIN bus](EN-Truma-CP-Plus-LIN) (firmware 0.2.41 or later). The heater tile must show values,
  then the connection is running.
- An **Aventa on the CP Plus**, registered (PR SET → Init), so it can be operated from the CP Plus.
- A **USB cable** from the panel to a laptop and a terminal at **115200 baud** (serial monitor of PlatformIO or the
  Arduino IDE, PuTTY …), see [Troubleshooting → serial console](EN-Troubleshooting).
- About 15 minutes; the panel has to stay on.

> **Harmless:** the capture **only listens**. The panel sends nothing new on the bus. At most it answers as an iNet
> Box as usual (with `still` not even that).

### ▶️ How to

1. Connect the panel via USB, open the terminal at 115200 baud (the panel may restart, that is normal).
2. Best type `log an` first and press Enter. Everything then also goes into the
   [debug log](EN-Troubleshooting) and is not lost if the terminal swallows something.
3. Type `lin assistent`, Enter.
4. The panel shows the first step, e.g.:
   ```
   --- Schritt / Step 7/21 ---
     Betriebsart KUEHLEN (COOL).
     Mode COOL.
     -> 1 + Enter = erledigt/done, 2 = ueberspringen/skip, 3 = nochmal/repeat, 0 = Ende/quit
   ```
5. Set exactly that on the **CP Plus**, then type **`1` + Enter** in the terminal. The panel keeps recording for a few
   seconds and then shows the result of the step:
   ```
   === Ergebnis / Result 7/21: Betriebsart KUEHLEN (COOL). ===
               ID 20  01  00  22  0B  00  00  FF  FF   (vorher / before)
   + 12,48 s ID 20  01 [05] 22  0B  00  00  FF  FF
     Geaenderte IDs / changed IDs: 20
   ```
   Changed bytes are shown in `[ ]`. *(Example values, not real.)*
6. **Only change the one thing the step asks for.** If a setting does not exist on your system: **`2` + Enter**
   (skip). Made a mistake: **`3` + Enter** (repeat the step). Quit: **`0` + Enter**.
7. At the end you see `##### Fertig / Done`. Now copy **the whole output from `##### LIN-Mitschnitt`** and send it in
   (see below).

**The steps** (names as on the CP Plus):

| No. | Set on the CP Plus |
|---|---|
| 1 | Air conditioner **OFF**, then don't touch anything for 15 s (idle measurement: what changes by itself?) |
| 2 | Air conditioner **ON**, mode **VENT** |
| 3–6 | Fan **LOW**, **MID**, **HIGH**, **NIGHT** |
| 7 | Mode **COOL** |
| 8–10 | Target temperature **20 °C**, **21 °C**, **26 °C** |
| 11 | Fan **AUTO** |
| 12 | Change the target with the Aventa's **infrared remote control** (shows what the Aventa reports by itself) |
| 13–14 | Mode **HOT**, **AUTO** |
| 15–17 | Light **ON**, one step **brighter**, **OFF** (only Aventas with light) |
| 18 | Air conditioner **OFF** |
| 19–20 | **Automatic climate control** (service menu ACC = ON) **AUTO 22 °C** on, off again |
| 21 | **Power the CP Plus off** briefly and on again (shows how the Aventa is registered). Only if the panel stays on! |

**More commands**

| Command | What it does |
|---|---|
| `lin` | status: which frame IDs are on the bus, how often, with their last content |
| `lin assistent` | the guided capture (above) |
| `lin mitschnitt` | free capture: every change at once, until `lin stop` (for your own experiments) |
| `lin stop` | stop, free the memory again |
| add `still` | e.g. `lin assistent still`: the panel does **not** answer as an iNet Box meanwhile. Only needed if a **real iNet Box** is on the bus (otherwise both interfere). |
| add `alles` | also shows the already known conversation CP Plus ↔ iNet Box (hidden otherwise) |

### 📮 Sending in the capture

1. Copy **the whole output** from `##### LIN-Mitschnitt` to `##### Fertig` from the terminal and save it as a text
   file, e.g. `aventa-capture.txt`.
   *Debug log on?* Then everything is in the log as well: web interface (editor) → Settings → Info → download the
   debug log, or with an SD card the file from `panel/logs`.
2. Add:
   - **Aventa model** (comfort/eco, 1st or 2nd generation, type plate) and its software version if known,
   - **CP Plus version** (service menu) and the **heater** (e.g. Combi 4 E),
   - the panel's firmware version (in the header of the capture),
   - which steps you skipped and whether anything was different from the description.
3. Send it as a [GitHub issue](https://github.com/cyclemat/simple-open-camper/issues) titled
   **"LIN capture Aventa"** (attach the file) or on [Discord](https://discord.gg/wvPvU5Mc6G) in the
   **#entwicklung** channel.

> **Privacy:** the capture only contains bytes from the Truma bus and the firmware version – no Wi-Fi data,
> passwords or location. The debug log may contain other messages of the panel as well; have a quick look before
> sending it.

### 🗺️ The plan

1. **Collect captures** *(now)*: ideally from different Aventas (comfort/eco, 1st/2nd generation) and CP Plus
   versions.
2. **Analyse:** which frame IDs belong to the Aventa, which bytes are mode, fan, target, light, state? How does the
   CP Plus register the Aventa? The result goes into the project as a protocol description (`docs/protokolle/`).
3. **Rebuild it in [Combi direct](EN-Truma-Combi-Direct)** *(beta)*: the panel talks to the Aventa itself. First on a
   test setup, then carefully in a vehicle together with a tester.
4. **One common Truma mode:** the panel detects by itself whether a CP Plus is on the bus (then iNet Box) or not (then
   it is the master itself), with all functions for heater and air conditioner.

Questions or results are welcome on [Discord](https://discord.gg/wvPvU5Mc6G). Thanks to everyone who joins in! 🙏
