# sEMG TinyML Prosthetic Hand

Dual-channel surface Electromyography (sEMG) acquisition hardware, on-device TinyML gesture classifier for ESP32-S3, and real-time 3D bionic hand simulator with a 1 kHz Web Serial oscilloscope.

---

## Overview

The system reads forearm muscle biopotentials from two antagonistic muscle groups, amplifies and band-limits the signals on a custom 2-layer Analog Front-End (AFE) PCB, executes real-time digital signal processing and TinyML inference on an **ESP32-S3-WROOM-1-N8R8** (ESP-IDF v5.5, FreeRTOS), and streams classification decisions or raw 1 kHz waveforms over USB-UART to a browser-based 3D prosthetic hand and oscilloscope.

Supported hand states:<br>
\- `REST` (0): Relaxed hand / baseline muscle tone<br>
\- `CLOSE` (1): Fist / flexion (Flexor muscles, CH1 on `GPIO4`)<br>
\- `OPEN` (2): Extended palm / extension (Extensor muscles, CH2 on `GPIO5`)

### Project Description & Design Notes

\- **Antagonistic Dual-Channel Sensing:** Instead of relying on a single amplitude threshold, the hardware measures both the anterior forearm flexor (`CH1`) and posterior extensor (`CH2`) relative to an electrically neutral elbow bone reference (Olecranon). This separates flexion (`CLOSE`) and extension (`OPEN`) intents directly at the physiological source.

\- **Single-Supply AFE & Hardware Calibration:** Powered from a single `3.3V` rail, the AFE establishes a `1.65V` mid-rail virtual ground (`VREF`) so bipolar sEMG swings fit the ESP32-S3 `ADC_ATTEN_DB_12` range (`0 - 3.3V`). Stage 1 (`INA333`) keeps gain moderate (`13.2x`) to avoid saturation from Ag/AgCl electrode half-cell DC offsets, followed by a 2nd-order Sallen-Key HPF (`20.24 Hz`), secondary AC gain (`22.28x`, `~294x` total), a 2nd-order LPF (`441.3 Hz`), `BAT54S` ADC protection clamps, and an `ADUM1201` digital isolator on the UART header for safe USB connection.

\- **Dual-Core Real-Time Processing & Anti-Chatter Pipeline:** Core 0 handles deterministic `1000 Hz` ADC sampling and UART command I/O, while Core 1 runs DC baseline tracking, `50 Hz` mains notch filtering, Hudgins feature extraction, and TinyML classification every `50 ms` (`200 ms` sliding window, 75% overlap). Raw tree probabilities pass through exponential smoothing (`alpha = 0.45`), a confidence/margin hysteresis gate (`0.62` / `0.18`), and `3/5` temporal majority voting before integrating proportional hand position (`0 - 100%`).

\- **Zero-Install Verification & Calibration:** The `UI/` module bundles Three.js and WebXR hand models offline and uses the browser Web Serial API so users can inspect `1 kHz` filtered waveforms (`scope.html`), tune thresholds or switch between real ADC and built-in synthetic sEMG (`MODE,ADC` / `MODE,SIM`), and visualize 3D hand actuation (`index.html`) without desktop dependencies.

---

## System Architecture

```text
Ag/AgCl Electrodes (CH1 Flexor, CH2 Extensor, Ref Olecranon)
        │
        ▼
Custom 2-Ch AFE PCB (3.3V Single Supply, VREF = 1.65V, Gain ~294x)
  INA333 (G=13.2x) -> 2nd-Order HPF (20.2 Hz) -> Gain (22.3x) -> 2nd-Order LPF (441 Hz) -> BAT54S Clamp
        │
        ▼
ESP32-S3 ADC1 (GPIO4 / GPIO5, 12-bit, 1000 Hz via esp_timer, Core 0)
        │
        ▼
Real-Time DSP (Core 1)
  DC EMA Tracker (alpha=0.002) -> 50 Hz Biquad Notch (Q=30) -> Sliding Window (200 ms, stride 50 ms)
        │
        ▼
Feature Extraction & TinyML Classification (Core 1 @ 20 Hz)
  Extended Hudgins Features -> Z-Score Scaling -> 15-Tree Inline Random Forest (emlearn)
  -> Probability EMA (0.45) + Hysteresis Gate + 3/5 Majority Voting -> Hand Position (0-100%)
        │
        ▼
USB-UART Telemetry (115200 bps: CMD / JSON @ 20 Hz, or RAWB @ 1000 Hz)
        │
        ▼
Browser Web UI (Web Serial API, Offline Three.js)
  ├── index.html : 3D Bionic Hand Simulator + Dual-Channel RMS Monitor
  └── scope.html : 2-Channel 1 kHz Oscilloscope + Live TinyML Telemetry & CSV Export
```

---

## Live Demo & Verification

### 3D Hand Control via Real Forearm sEMG

| `REST` (Relax) | `CLOSE` (Fist) | `OPEN` (Extended Palm) |
| :---: | :---: | :---: |
| ![Live Rest](docs/images/live_hand_rest.jpg) | ![Live Close](docs/images/live_hand_close.jpg) | ![Live Open](docs/images/live_hand_open.jpg) |

### 1 kHz Web Oscilloscope States

| `REST` Waveform | `CLOSE` Waveform | `OPEN` Waveform |
| :---: | :---: | :---: |
| ![Scope Rest](docs/images/scope_state_rest.png) | ![Scope Close](docs/images/scope_state_close.png) | ![Scope Open](docs/images/scope_state_open.png) |

### Electrode Placement

| CH1: Flexor Carpi / Digitorum (`GPIO4`) | CH2: Extensor Digitorum (`GPIO5`) |
| :---: | :---: |
| ![CH1 Flexor](docs/images/electrode_ch1_flexor.jpg) | ![CH2 Extensor](docs/images/electrode_ch2_extensor.jpg) |

---

## Hardware & Analog Front-End (`sEMG/`)

The custom board integrates two sEMG analog channels and the `ESP32-S3-WROOM-1-N8R8` MCU on a single 2-layer PCB designed in Altium Designer (`sEMG/Altium_sEMG_PCB/`).

### Fabricated Signal Chain (Synced with Altium Schematic & LTspice)

| Stage | Topology / IC | Component Values | Measured / Simulated Spec |
| :--- | :--- | :--- | :--- |
| **Power Supply** | `LM1117-3.3` (`U6`) + `FL1` (`BLM21BD601SZ1D`) | USB Type-C (`J3`) or Battery (`BAT+/-`) | `5V` -> `3V3` digital + `3V3A` isolated analog rail |
| **Virtual Ground & Ref** | `MCP6004` (`U1A`, `U1B`) | `R15 = R17 = 10 kOhm`, `C9 = 1 uF` | `VREF = 1.65V` mid-rail bias + buffered `REF_ELECTRODE` (`JP2`) |
| **Input Bias & RF Filter** | Differential RC + bias | `R2 = R3 = 47 kOhm`, `C12 = 100 pF`, `R1 = R4 = 10 MOhm` | Rejects RF pickup and biases floating electrode inputs to `VREF` |
| **Stage 1: In-Amp** | `INA333AIDGKR` (`U3`, `U4`) | `RG = 8.2 kOhm` (`R5`, `R10`) | $G_1 = 1 + 100\text{k}\Omega / 8.2\text{k}\Omega \approx 13.2\times$ |
| **Stage 2: 2nd-Order HPF** | Sallen-Key HPF (`U1D`, `U5B`) | `C14 = C15 = 100 nF`, `R27 = 56.2 kOhm`, `R22 = 110 kOhm` | $f_c \approx 20.24\text{ Hz}$, $Q \approx 0.700$ (blocks electrode DC offset) |
| **Stage 3: AC Gain** | Non-inverting Op-Amp (`U1C`, `U5C`) | `R21 = 4.7 kOhm`, `R23 = 100 kOhm` | $G_2 = 1 + 100\text{k}\Omega / 4.7\text{k}\Omega \approx 22.28\times$ ($G_{total} \approx 294\times$) |
| **Stage 4: 2nd-Order LPF** | Sallen-Key LPF (`U5A`, `U5D`) | `R24 = R25 = 25.5 kOhm`, `C17 = 20 nF`, `C11 = 10 nF` | $f_c \approx 441.3\text{ Hz}$, $Q \approx 0.707$ (anti-aliasing for 1 kHz ADC) |
| **Output Clamp** | RC + Dual Schottky (`D1`, `D2`) | `R26 = 2 kOhm`, `C16 = 1 nF`, `BAT54S` | Clamps output safely within `0V - 3.3V` for ESP32-S3 ADC |

> Note: `sEMG/THIET_KE_AFE_PA2.md` documents an earlier `851x` high-gain theoretical iteration (`G1=10.1x`, `G2=84.3x` with active DRL). The fabricated PCB (`sEMG.SchDoc`, `PCB1.PcbDoc`), LTspice netlists (`BioHand_Full_CH1.asc`), and firmware thresholds are all tuned for the `294x` hardware configuration above. Altium DRC (`Design Rule Check - PCB1.drc`) passes with **0 violations**.

### Schematic, PCB & Assembled Hardware

| Altium Schematic | 2-Layer PCB Layout |
| :---: | :---: |
| ![Altium Schematic](docs/images/altium_page1.png) | ![PCB Layout](docs/images/pcb_layout_altium.png) |

| Fabricated Bare PCB | Assembled PCB (with ADUM1201 UART Isolator) |
| :---: | :---: |
| ![Bare PCB](docs/images/pcb_bare_board.jpg) | ![Real PCB](docs/images/pcb_real_hardware.jpg) |

### LTspice Verification (`sEMG/simulation/`)

| Full CH1 Schematic | AC Bode Response (20 Hz - 441 Hz) | Transient sEMG Burst Simulation |
| :---: | :---: | :---: |
| ![LTspice Schematic](docs/images/ltspice_schematic_real.png) | ![LTspice AC Bode](docs/images/ltspice_ac_bode_real.png) | ![LTspice Transient](docs/images/ltspice_tran_semg_real.png) |

---

## TinyML Pipeline (`model_tinyml/`)

Two training pipelines are provided under `model_tinyml/scripts/`, along with DSP preprocessing (`preprocessing.py`):

1. **Inline C Random Forest (`train_universal.py`) - Active in Firmware**<br>
   \- Extracts 4 time-domain Hudgins features per channel (`RMS`, `MAV`, `WL`, `ZC`) over `200 ms` windows (`stride = 50 ms`), applies Z-score `StandardScaler`, trains a balanced 15-tree `RandomForestClassifier` (`max_depth = 7`, 80/20 stratified split), and exports an inline C header via `emlearn` (`semg_model_universal.h`).
2. **Quantized TFLite MLP (`train_tensorflow_tinyml.py`)**<br>
   \- Extracts 6 Extended Hudgins features per channel (`RMS`, `MAV`, `WL`, `ZC`, `SSC`, `WAMP`, 12 total inputs) over `200 ms` windows (`stride = 25 ms`), trains a Keras MLP (`48 -> Dropout(0.1) -> 24 -> Softmax(3)`), applies INT8 Post-Training Quantization, and exports `model_data.h` (`6,760 bytes`, `92.22%` 80/20 test accuracy on `EMG-data.csv` Subject 1; see [model_tinyml/README_MODEL.md](model_tinyml/README_MODEL.md)).

### Setup & Training

```bash
cd model_tinyml
python -m venv .venv
# Linux/macOS: source .venv/bin/activate
# Windows PowerShell: .\.venv\Scripts\Activate.ps1
pip install -r requirements.txt

# Train Random Forest and export C header
python scripts/train_universal.py --csv dataset/EMG-data.csv --channels channel1 channel5

# Or train INT8 TFLite MLP
python scripts/train_tensorflow_tinyml.py --csv dataset/EMG-data.csv --epochs 100
```

> Raw `.csv` datasets (`EMG-data.csv`, `ch2_dataset.csv`) and `*.bin` files are excluded by `.gitignore`. Place your dataset CSV in `model_tinyml/dataset/` before running training.

---

## ESP32-S3 Firmware (`firmware_esp32s3/` & `firmware_esp32s3_ch2_demo/`)

Built on **ESP-IDF v5.5** (`CONFIG_IDF_TARGET="esp32s3"`, `240 MHz`, `8 MB` flash, `1000 Hz` FreeRTOS tick):

\- **Core 0 (`adc_sampler.c`, `main.c`, `telemetry.c`)**:<br>
&nbsp;&nbsp;\- `esp_timer` triggers every `1000 us` (`1000 Hz`), reads `ADC1_CH3` (`GPIO4`, Flexor) and `ADC1_CH4` (`GPIO5`, Extensor) at 12-bit (`ADC_ATTEN_DB_12`), and pushes samples to a 512-element FreeRTOS queue.<br>
&nbsp;&nbsp;\- Polls UART0 (`115200 bps`, `GPIO43/44`) for live control commands and logs heap/drop diagnostics every 5 s (when not in `RAW` mode).

\- **Core 1 (`dsp_filters.c`, `feature_extractor.c`, `gesture_classifier.c`)**:<br>
&nbsp;&nbsp;\- **DSP**: Slow DC baseline EMA tracker (`alpha = 0.002`, initialized at `2048` LSB / `1.65V`) followed by a biquad `50 Hz` Notch filter (`Q = 30.0`, `Fs = 1000 Hz`).<br>
&nbsp;&nbsp;\- **Features**: Computes 6 Hudgins features per channel (`ZC = 15`, `SSC = 15`, `WAMP = 24` calibrated for the `294x` PCB gain) and Z-score normalizes the 8 tree inputs `[RMS1, MAV1, WL1, ZC1, RMS2, MAV2, WL2, ZC2]` scaled to `int16_t`.<br>
&nbsp;&nbsp;\- **Classifier & Kinematics**: Runs the 15-tree Random Forest (`semg_model_universal.h`), applies probability EMA (`alpha = 0.45`), confidence/margin hysteresis (`conf >= 0.62`, `margin >= 0.18`), `3/5` majority voting debounce, and integrates proportional hand position (`0.0%` Open to `100.0%` Close).

### Firmware Variants

\- `firmware_esp32s3/`: Primary 2-channel hardware acquisition firmware. Currently embeds the 15-tree CH2-only calibrated Random Forest (`semg_model_universal.h`) while sampling both `GPIO4` and `GPIO5` and streaming dual-channel `RMS1`/`RMS2`.<br>
\- `firmware_esp32s3_ch2_demo/`: Single-channel demo variant adding runtime CH2 control modes (`CH2,TINYML`, `CH2,LEVEL`, `CH2,TOGGLE`), live rest calibration (`CH2,CAL`), custom RMS thresholds (`CH2,TH,<lo>,<hi>`), and synthetic CH1 coupling in `SIM` mode.

### Serial Telemetry Protocol (`115200 bps`)

Send commands over UART (newline-terminated) to switch input sources and stream formats dynamically:

| Command | Effect |
| :--- | :--- |
| `MODE,ADC` / `MODE,SIM` | Switch between real AFE ADC (`GPIO4`/`GPIO5`) and built-in synthetic sEMG generator |
| `SIM,AUTO\|REST\|CLOSE\|OPEN` | Select synthetic sEMG gesture waveform |
| `FMT,CMD` (default) | Stream 20 Hz decision line: `CMD,<GESTURE>,<CONF>,<POS>,<ACT1>,<ACT2>,<RMS1>,<RMS2>,ACCEPT` |
| `FMT,JSON` | Stream 20 Hz JSON telemetry with timestamp, raw sample, `rms1`, `rms2`, `intent`, `conf`, `pos`, `lat_us` |
| `FMT,RAW` | Stream 1000 Hz Notch-filtered waveforms batched in 10-sample hex frames: `RAWB,<ts>,<60-hex>` |
| `HELP` | Print supported commands over UART log |

### Build & Flash (Windows ESP-IDF v5.5.1)

```powershell
# 1. Initialize ESP-IDF environment (adjust IdfId to match your installation)
& "C:\Espressif\Initialize-Idf.ps1" -IdfId "esp-idf-29323a3f5a0574597d6dbaa0af20c775"

# 2. Build firmware
cd firmware_esp32s3
idf.py build

# 3. Put board into UART bootloader manually (board has no auto-reset circuit):
#    Hold BOOT (IO0) -> press & release RESET (EN) -> release BOOT
idf.py -p COM8 flash

# 4. Press & release RESET (EN) to run firmware, then monitor:
idf.py -p COM8 monitor
```

---

## Web 3D Simulator & Oscilloscope (`UI/`)

The web interface runs 100% offline with bundled Three.js libraries and `.glb` hand assets, communicating directly with the ESP32-S3 via the browser **Web Serial API** (Chrome or Edge at `115200 baud`).

| 3D Hand Simulator (`index.html`) | 2-Channel 1 kHz Oscilloscope (`scope.html`) |
| :---: | :---: |
| ![3D Hand UI](docs/images/web_3d_hand_real.png) | ![Web Scope UI](docs/images/web_scope_real.png) |

\- **`UI/index.html`**: 3D rigged prosthetic hand with smooth pose transitions (`1`: Relax, `2`: Fist, `3`: Open, or live ESP32-S3 TinyML decisions) and a real-time dual-channel RMS bar/line monitor.<br>
\- **`UI/scope.html`**: Dual-channel 1000 Hz waveform oscilloscope (`RAWB` mode), DC bias / Vpp / RMS / activation readouts for CH1 & CH2, live TinyML inference monitor, UART command console, and CSV waveform export.

### Run Locally

```bash
cd UI
python server.py 8000
# Open Chrome or Edge at:
# - http://localhost:8000/index.html  (3D Hand Simulator)
# - http://localhost:8000/scope.html  (2-Channel Oscilloscope)
```

---

## Repository Structure

```text
sEMG_TinyML_Prosthetic_Hand/
├── docs/images/                # Hardware, LTspice, oscilloscope, and live hand figures
├── firmware_esp32s3/           # Primary 2-channel ESP-IDF v5.5 firmware for ESP32-S3
├── firmware_esp32s3_ch2_demo/  # Single-channel (CH2) TinyML / Level / Toggle demo firmware
├── model_tinyml/               # DSP preprocessing, RF & TFLite training scripts, exported headers
│   ├── models/                 # model_data.h (INT8 TFLite), semg_model_universal.h (emlearn RF)
│   └── scripts/                # preprocessing.py, train_universal.py, train_tensorflow_tinyml.py
├── sEMG/                       # Analog Front-End documentation, Altium PCB & LTspice simulations
│   ├── Altium_sEMG_PCB/        # Schematic, 2-layer PCB, BOM, DRC (0 violations), Gerbers
│   ├── simulation/             # LTspice .asc schematics, .cir netlists, PWL waveforms, models
│   └── THIET_KE_AFE_PA2.md     # Earlier 851x AFE design reference
└── UI/                         # Offline Three.js 3D Hand Simulator & Web Serial 1 kHz Oscilloscope
    ├── assets/                 # WebXR 3D hand models (.glb / .fbx) and textures
    ├── js/                     # app.js, handModel.js, bionicHand.js
    ├── index.html              # 3D Hand Simulator + RMS Monitor
    ├── scope.html              # Dual-channel 1000 Hz Oscilloscope + tinyml_ch2_web.js
    └── server.py               # Local HTTP server with no-cache headers
```
