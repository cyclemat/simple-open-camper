# 🔥 Heating (Truma, Alde, diesel heater)

**Settings → Gas/Heating** on the panel · **Gas/Heating** tab in the editor

## Operation

- Heaters are set up under **Settings → Gas/Heating** (editor: **Gas/Heating** tab): diesel heaters via
  **search heater**, the Truma iNet X via **"iNet X koppeln"** (pair iNet X), wired heaters under **heating on the
  LIN bus**.
- Only **one** wired heater runs at a time (CP Plus, Combi direct, Alde, Autoterm **or** Webasto). Cables and levels:
  [Wired connections](EN-Wired-Connections).
- A **long press** on the heater tile opens its control page.
- A heater can also hang on a [satellite](EN-Satellites) and is then controlled on the panel the same way.
- **Faults in plain language** *(beta)*: when the Truma reports a fault with a number, **"What does this mean?"**
  explains it – meaning, what you can check yourself and hints for the workshop. The texts are on the SD card; the tool
  `tools/truma_fehlertexte.py` creates the complete file from the Truma Diagnostic Suite:
  [Truma error texts](EN-Truma-Error-Texts).

- **EisEx button on the heating page** *(beta, since 0.2.37)*: for the regulator heater of the **Truma DuoControl** or
  **MonoControl CS** (EisEx), the full page "Heating" can show an **EisEx on/off** button at the top right. In the
  editor tap the heating page → **EisEx switch** → choose a switch or relay (satellite relay, Zigbee, Shelly, virtual
  switch). The EisEx wire then goes to this relay instead of the original switch; the thermostat in the regulator still
  only heats in the cold. Nothing chosen = no button.

## Supported devices

| Device | Connection | Status |
|---|---|---|
| [Truma CP Plus](EN-Truma-CP-Plus-LIN) | wired, LIN bus | beta |
| [Truma Combi without CP Plus](EN-Truma-Combi-Direct) | wired, LIN bus | beta, untested |
| [Truma iNet Box](EN-Truma-iNet-Box) | Bluetooth | beta |
| [Truma iNet X](EN-Truma-iNet-X) | Bluetooth |  |
| [Alde Compact](EN-Heater-Alde) | wired, LIN bus | beta |
| [Diesel heater](EN-Heater-Diesel) (Vevor/Hcalory, HeaterCC, Booyood …) | Bluetooth | Nordkapp Air tested, others beta |
| [Autoterm Air 2D/4D (Planar)](EN-Heater-Autoterm) | cable (UART, 5 V) or Bluetooth adapter | beta, untested |
| [Webasto (Thermo Top, Air Top)](EN-Heater-Webasto) | cable (W-Bus) | beta, untested |
| [Truma Trumatic C 3402/4002/6002](EN-Heater-Trumatic-C) (replace analogue control panel) | cable at the panel connector, satellite only | beta, untested |

---

← Back to the [start page](EN-Home)
