# Protocol discovery

How we worked out what the panel and the roof control box say to each other. The result is in
[../docs/protocol.md](../docs/protocol.md).

- `captures/`: raw Kingst LA1010 recordings (KingstVIS `.kvdat`), each with a note on what was pressed and what it showed.
  Captures 4–7 are also the firmware's decoder test.
- `analysis/`: Python scripts. No packages needed.

| Script | What it does |
| --- | --- |
| `kvdat.py FILE [START_US END_US]` | Reads `.kvdat` files. Prints a summary per channel, or an ASCII waveform |
| `tm1628.py FILE STB_A STB_B CLK DIO [MAX]` | Decodes every frame on both strobes |
| `frames.py FILE STB CLK DIO` | Dumps one strobe's frames for the [firmware's decoder test](../firmware/homekit/test/run.sh) |

Captures 4–7 use channels 12 (STB a), 13 (STB b), 14 (CLK) and 15 (DIO):

```bash
python3 discovery/analysis/tm1628.py discovery/captures/2026-12-21_capture-4.kvdat 12 13 14 15 20
```
