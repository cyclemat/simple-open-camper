# Truma error texts in plain language (beta)

**Settings → Gas/Heating → [Heating](EN-Heating)**

### ⚠️ What does “Fault, code 504” mean?

*(Beta – not tested on any panel yet. Feedback welcome as a
[GitHub issue](https://github.com/cyclemat/simple-open-camper/issues))*

When the Truma heater reports a fault or warning with a number, the panel shows the button **“What does this mean?”** in
the heater window and on the heater page. It opens a window with:

- the **meaning** of the error,
- **What to do** – what you can check yourself,
- **For the workshop** – service code (e.g. “E504H”) and repair hints.

This works with **Truma CP Plus on the LIN bus**, **Truma Combi direct** and **iNet X**, also when the heater is
connected to a [satellite](EN-Satellites). The iNet Box and Alde do not report an error number.

**The texts are on the SD card, not in the firmware.** They come from Truma and must not be distributed with the
project. Without the file the panel shows just “Fault, code …” as before.

#### Ready-made file to download

For a quick start there is a **free collection** of the most important fault codes (Combi gas before and from 2018,
older Combi D, VarioHeat, AquaGo, air conditioner – about 70 codes with meaning and remedy). The texts are our own short
descriptions based on Truma's public operating instructions, no warranty – they may be passed on:

- **[truma-fehler-en.txt](https://github.com/cyclemat/simple-open-camper/raw/main/TrumaSD_Files/truma-fehler-en.txt)** (English) · **[truma-fehler-de.txt](https://github.com/cyclemat/simple-open-camper/raw/main/TrumaSD_Files/truma-fehler-de.txt)** (German)
- Download (right-click → "Save link as") and copy it to the `panel/` folder on the SD card. If the panel has already
  created the example file there, simply overwrite it.
- The collection itself (for other tools): [TrumaSD_Files](https://github.com/cyclemat/simple-open-camper/tree/main/TrumaSD_Files).

More detail (service codes, workshop hints, about 1200 errors) comes with your own file from the Truma Diagnostic
Suite (below).

#### The file on the SD card

- Location: `panel/truma-fehler-en.txt` on the SD card (German `truma-fehler-de.txt` etc.). If there is no file in the
  panel language, the panel uses the English one, otherwise the German one.
- **If there is no file on the card**, the panel creates a small **example file** with two error numbers and no texts
  the first time the heater is opened. An existing file is never overwritten.
- One line per error:

  ```
  key|type|meaning|what to do|service|service hints
  504|E|<meaning>|<what to do>|<service code>|<hints for the workshop>
  D504|E|…
  ```

  - **Key:** the error number (applies to all Combi). With a family letter the line applies to one device family only
    and takes precedence: `G` Combi gas, `D` Combi D from 2018, `DA` older Combi D.
  - **Type:** `W` warning, `E` fault.
  - Line breaks in the text as `\n`, lines starting with `#` are comments. The file can be edited with any text editor
    (UTF-8).

#### Creating the complete file

The tool [`tools/truma_fehlertexte.py`](https://github.com/cyclemat/simple-open-camper/raw/main/tools/truma_fehlertexte.py) (in the project, can be downloaded on its own, Python 3, no extra packages) creates the complete file from the
data of the **Truma Diagnostic Suite** on your own computer. After installation it is located in
`C:\Program Files\Truma\DiagnosticSuiteTC\Data\ProductInfos` and contains 8 languages (de, en, fr, es, it, nl, da, sv):

```
python tools/truma_fehlertexte.py --suite "C:\Program Files\Truma\DiagnosticSuiteTC\Data\ProductInfos"
python tools/truma_fehlertexte.py --suite "…\ProductInfos" --lang de,en      # only some languages
```

The files are written to `tools/truma-db/sd/` (about 0.5 MB per language, roughly 1200 errors); `.gitignore` excludes
this folder. Copy the matching file to the SD card into the `panel/` folder. The texts are © Truma: for personal use
only, do not pass on or publish.

#### Memory

The panel does not keep the texts in RAM. The first time it looks something up after the file changed, it creates a
small **index** next to it (`truma-fehler-en.idx`, about 10 KB: error number → position in the file). After that it
finds the entry by binary search with about 11 short reads and reads only that one line. The search runs in the
background, so the screen stays responsive. If the text file is changed, the panel rebuilds the index by itself.

---

← Back to [Heating](EN-Heating)
