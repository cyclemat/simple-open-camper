# Old hardware wanted – legacy support

**Our goal: nothing in your camper should become e-waste just because the manufacturer says "not available anymore".**

The control panel is broken but the heater still works? The old battery monitor hasn't been supported for years and
there is no replacement? That is exactly what Simple Open Camper is for. The panel should step in as **legacy
support**: it talks to the devices that still work and replaces the part that is missing.

To do that, we first have to understand how the devices talk to each other. And that only works with real hardware on
the bench.

## 🔧 What we are looking for

Anything in a caravan or motorhome that communicates by wire or radio, old, retired or broken is fine:

- **Control panels and displays**: old Truma, Alde and Webasto control panels, vehicle panels, tank displays
- **E-blocks and power units**: control centres, distribution boxes, chargers from the power unit (e.g. CBE,
  Nordelettronica, Schaudt)
- **Heaters and air conditioners**: control boards, control panels, complete units
- **Sensors**: tank and level probes, gas bottle scales, temperature sensors
- **Battery monitors and battery electronics**: from the small old battery monitor to a BMS
- **Anything for which there are no more spare parts or updates**

**Broken is fine.** A display with cracked glass or a heater with a faulty burner: as long as the electronics still
talk, we can learn from them.

## 🔍 What happens to the parts

1. **Listening in:** on the test bench we capture the data traffic (LIN, CI bus, RS485, CAN and others) and work out
   what each message means.
2. **Documenting:** the protocol is written down so others can build on it.
3. **Building it in:** the device becomes a supported module in Simple Open Camper, for everyone and free of charge.

We don't copy anyone else's code. Every implementation is our own; only the knowledge of the protocol comes from the
analysis (see [Sources and licences](EN-Sources-and-Licences)).

## 📦 Got something to give away?

Get in touch before something ends up in the bin:

- 💬 **[Discord](https://discord.gg/wvPvU5Mc6G)**, channel **`#old-silicon`** (international, English and German): tell us briefly what you have. We'll sort out shipping directly.
- 🐞 Or as a **[GitHub issue](https://github.com/cyclemat/simple-open-camper/issues)**

Photos of the **type plate and the connectors**, plus the vehicle's year of manufacture, help a lot.

**You can help without hardware, too:** wiring diagrams, manuals, connector pinouts or bus recordings are worth their
weight in gold. And if you still use a device we don't support yet: tell us about it. Maybe we can keep it running
together.

Which devices don't work yet, and why, is listed under [Unsupported devices](EN-Unsupported-Devices).

---
[Contributing and support](EN-Contributing) · [Deutsch](Alte-Hardware)
