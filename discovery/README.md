# Protocol discovery

Goal: figure out what the keypad and the roof control box say to each other over CTRL.

Plan:
1. Measure CTRL voltages and ground with a meter (see [../docs/safety.md](../docs/safety.md)).
2. Capture with the Kingst LA1010 + KingstVIS through a suitable isolated or level-shifted tap.
3. Run the experiments in [../docs/protocol.md](../docs/protocol.md), one change per capture.
4. Decode with scripts in `analysis/` and write findings back into `protocol.md`.
5. Later, port capture to the ESP32 (RMT peripheral) with a small web dashboard.

- `captures/`: raw files named `YYYY-MM-DD_<experiment>.kvdat` plus a `.csv` export, with a line in
  [../docs/log.md](../docs/log.md) for each.
- `analysis/`: Python scripts.
  - `kvdat.py`: reads KingstVIS `.kvdat` files directly (no CSV export needed), prints a per-channel
    summary or an ASCII waveform: `python3 discovery/analysis/kvdat.py FILE [START_US END_US]`.
