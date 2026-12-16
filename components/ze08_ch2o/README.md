# ZE08-CH2O external component rewrite
[Yamada-da/winsen_ze08_ch2o](https://github.com/Yamada-da/winsen_ze08_ch2o) <br/>
Fixes sporadic `Bad response header from ZE08` / `Timeout waiting for ZE08 response` warnings and removes main-loop blocking.

- **Non-blocking**: `update()` now only sends the query; frames are parsed by a state machine in `loop()`. The old busy-wait could block the main loop for up to 1s.
- **Frame sync + checksum**: bytes are scanned for the `FF 86` header and data is published only after the checksum passes; misalignment caused by noise or partial frames recovers automatically.
- **Timeout self-healing**: after 3 consecutive timeouts the Q&A-mode command is re-sent, covering modules that stayed in active-upload mode due to power-up timing. Unsolicited active-mode frames are accepted as valid data, so readings never stop.
- **User config**: removed the hard-coded 5 s interval in `setup()`; `update_interval` in YAML now takes effect.
- **Component status**: timeouts / recovery set and clear the component warning, visible in Home Assistant.

Python files and YAML usage are unchanged — just replace the `components/ze08_ch2o/` folder.

---------------------------
## Original README
forked from [haplm/winsen_ze08_ch2o](https://github.com/haplm/winsen_ze08_ch2o)
# Support for Winsen ZE08-CH2O in ESPHome

This is a simple external component (as required by ESPHome 2025.2 and later) enabling use of Winsen ZE08-CH2O in ESPHome / Home Assistant.

It is based on the code published here: https://gist.github.com/cretep/f96606dc6a4eae0d85993d6085959220

How to use it:
1. The component needs to reside inside the ESPHome configuration directory (where you have your YAML definitions for your ESPHome devices). In my case, I have created a new directory `components`, where I have placed the directory `ze08_ch2o` (and its content). Full path is then `config/esphome/components/ze08_ch2o`
2. Insert the snippet in `sample_config.yaml` into your YAML definition, and adapt as needed
3. Install the YAML (ie. compile everything), hopefully there are no issues

If anyone has the skill to adapt this into a regular ESPHome component, please feel free to do it
