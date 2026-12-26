# UART ADC Viewer

**English** | [Español](README.md)

Desktop application that receives blocks of ADC samples from a microcontroller
and plots them in real time. The interface uses PyQt6 and pyqtgraph; the
communication uses pyserial. The labels of the interface are in Spanish: the
table of controls below gives their translation.

## Current status

- Receives multichannel windows that are coherent in time.
- Reads `uint16_t` samples interleaved by instant.
- Checks COBS, CRC-16/CCITT-FALSE, version, type and length of each frame.
- Discards an invalid frame and continues from the next delimiter.
- Keeps an independent buffer for each channel received.
- Plots voltage and current with configurable scales in V and A.
- Shows RMS voltage and current, DC levels, frequency, active and apparent
  power, power factor and THD from `MSG_POWER_MEASUREMENTS` (`0x06`). It is
  still compatible with the old voltage measurements `0x02`.
- Includes a monitor of the printable ASCII characters received by UART.
- The monitor identifies the valid binary frames as `MSG_SAMPLES (0x01)`,
  `MSG_MEASUREMENTS (0x02)` or `MSG_POWER_MEASUREMENTS (0x06)` and shows the
  sequence, timestamp and relevant diagnostic fields. Non-printable binary
  bytes are left out of this view.
- Reads the validity flags of the firmware. It never shows an invalid THD, sent
  as zero, as if it were a measurement of 0 %.
- Shows Q1 (fundamental reactive, with sign), D (distortion) and N (non-active)
  according to IEEE 1459 when it receives `MSG_POWER_MEASUREMENTS` version 2.
  It marks the sign of Q1 as provisional while the phase is not calibrated, and
  hides Q1/D if the firmware reports that the fundamental cannot be determined.
- Shows in the header the sampling frequency reported by each `MSG_SAMPLES`
  frame, separate from the measured electrical frequency.
- Allows configuring port, baud rate, history and vertical scale.
- Includes a three-channel simulator and unit tests of the protocol.
- Uses an explicit state machine (`DISCONNECTED`, `CONNECTING`, `CONNECTED`,
  `ACQUIRING`, `PAUSED`, `STALE` and `ERROR`). It keeps the last capture and
  marks it as frozen after a timeout or a disconnection.
- Detects invalid CRC, sequence jumps and rollover, clipping with margin,
  timeout and frequency outside the configurable operating range.
- Includes profiles and persistent preferences through `QSettings`.
- Rejects non-finite measurements, invalid negative values and samples that
  exceed the declared ADC resolution.
- Matches the sample and measurement messages by `timestamp_us` before updating
  the cards.
- Uses NumPy circular buffers and extracts only the region needed for the plot.

The viewer currently implements `MSG_SAMPLES`, `MSG_MEASUREMENTS` and
`MSG_POWER_MEASUREMENTS`. The status, configuration and error messages are still
reserved.

## Architecture

```text
Microcontroller                          PyQt application

Timer → ADC → DMA → block         UART → reader thread → StreamDecoder
                    ↓                                     ↓
              CRC16 + COBS                          valid blocks
                    ↓                                     ↓
                 UART DMA                         buffers per channel
                                                          ↓
                                                    periodic plot
```

The serial port is read outside the graphical thread. The interface is updated
every 40 ms, not for each sample received.

## Installation

```bash
cd software/uart_adc_viewer
python3 -m venv .venv
source .venv/bin/activate       # Windows: .venv\Scripts\activate
python -m pip install -r requirements.txt
```

## Release executables

The releases tagged `v*` automatically generate self-contained executables for
Windows and Linux with PyInstaller, together with `LICENSE`,
`THIRD_PARTY_NOTICES.md` and `SHA256SUMS`. Check the hash before running a
downloaded binary.

To build an executable locally (on Windows use `;` instead of `:` in
`--add-data`):

```bash
python -m pip install -r requirements-build.txt
python -m PyInstaller --noconfirm --clean --onefile --windowed \
  --name power-meter-uart-viewer \
  --add-data "LICENSE:." \
  --add-data "../../THIRD_PARTY_NOTICES.md:." \
  --distpath dist --workpath build --specpath . \
  --paths . app.py
```

The executable is created in `dist/`. PyInstaller does not sign it, so Windows
SmartScreen may show a warning.

## Test without a microcontroller

Terminal 1 (Linux/macOS):

```bash
python -m tools.simulator
```

The simulator prints the name of the virtual port, for example `/dev/pts/7`,
and transmits three sine channels. In another terminal:

```bash
python app.py
```

Choose that port, `921600` baud, and press **Conectar** (*Connect*).

On Windows, use two linked virtual ports (for example, com0com) and give the
transmitting one to the simulator:

```powershell
python -m tools.simulator --port COM10
```

## Use with the microcontroller

1. Configure the UART as 8N1, without flow control, initially at 921600 baud.
2. Implement the frames of [PROTOCOL.md](PROTOCOL.md) (in Spanish).
3. Send multichannel blocks of 32 to 256 samples per channel. 128 is recommended.
4. Connect the port, choose the visible history and press **Conectar**.

The recommended implementation on the microcontroller side is in
[MICROCONTROLLER_INTEGRATION.md](MICROCONTROLLER_INTEGRATION.md) (in Spanish).

## Controls of the interface

| Control | Meaning | Function | Initial value |
|---|---|---|---:|
| `Puerto` | Port | Serial port detected by the system | — |
| `Baud` | Baud | UART speed | 921600 |
| `Ventana` | Window | Visible time interval, between 0.0002 and 0.10 s | 0.1 s |
| `Y mín` | Y min | Lower limit of the plot | 0 |
| `Y máx` | Y max | Upper limit of the plot | 4095 |
| `Actualizar puertos` | Refresh ports | Lists the serial ports again | — |
| `Pausar` | Pause | Freezes the plot without stopping the UART reception | — |
| `Ocultar UART` | Hide UART | Hides or shows the ASCII monitor | — |
| `Limpiar UART` | Clear UART | Deletes the history of the ASCII monitor | — |
| `Conectar` | Connect | Opens or closes the connection | — |
| `Configuración` | Settings | Opens preferences, alarms, log and profiles | — |

The plot has two modes, in **Configuración → Adquisición** (*Settings →
Acquisition*):

- `Fija (trigger)`: default value. It looks for a rising edge in the voltage and
  applies the same window to voltage and current, so their phase relation is
  kept.
- `Tiempo real` (*Real time*): moves the window continuously with the latest
  samples.

In both modes the time axis is built with the `timestamp_us` of each block
(extended beyond the 32-bit overflow), not with the sample index. The curve is
cut when a block does not start where the previous one ended (tolerance of half
a sample), when `sequence` jumps or when the sampling rate changes. In this way
a loss or a restart is not shown as a continuous waveform.

## Persistent settings

The `QSettings` organization is `UTN R4053 Grupo 5` and the application is
`Power Meter UART ADC Viewer`. The operating system decides the location
(Windows Registry or a user preferences file); nothing is written inside the
repository. The current schema is version 3. At start, the application combines
default and saved values, replaces only the invalid ones and records the
corrections in the technical monitor.

The dialog has the tabs Communication, Acquisition, Display, Quantities,
Alarms, Log and Advanced. Scales, decimals, colors, window, visibility and
alarms are applied while running. Baud rate and read timeout stay pending until
a reconnection. The built-in profiles `Laboratorio` and `Simulación` cannot be
deleted; custom profiles can be created, duplicated, renamed, deleted, imported
and exported as JSON.

The options to save or export tests, full pause and optional cleaning of the
parser stay hidden until there is code that gives them a real effect.

Units: the protocol always carries V and A. The cards accept `V`/`mV` and
`A`/`mA` and apply the conversion factor (1.5 V is shown as `1500 mV`); other
values are rejected. The plot uses V and A, and pyqtgraph adjusts the SI prefix
of the axis. The unit of the cards is changed in the profile
(`magnitudes/voltage_unit` and `magnitudes/current_unit`). The test
`test_cards_and_axes_agree_on_units` checks that cards and axes agree.

The exported JSON files contain schema version, date, application version,
profile and validated preferences. Unknown fields are ignored and the file has
no executable code. The calibration uses the independent group `calibration/`:
restoring the preferences does not delete gain or offset. Error states, samples,
frozen captures, sequences and time counters are not saved.

The left axis is the voltage in V and the right axis the current in A. The
linear conversion `count × gain + offset` is configured per channel in the
Display tab. `V mín` and `V máx` change the voltage axis; the current axis has
an independent autoscale.

To observe signals of up to 20 kHz the window can be reduced to 0.2 ms. The
microcontroller must sample above 40 kS/s to avoid aliasing; at least 200 kS/s
is recommended, for about 10 samples per cycle at 20 kHz. The viewer cannot
recover information that the ADC did not sample.

The raw samples are not converted to volts yet. The RMS values arrive already
calculated by the firmware and are shown directly in volts.

## Project structure

```text
uart_adc_viewer/
├── app.py                         Entry point
├── adc_viewer/
│   ├── main_window.py             Interface, buffers and plot
│   ├── protocol.py                COBS, CRC and formats 0x01/0x02/0x06
│   └── serial_worker.py           UART reading in a separate thread
├── tools/
│   └── simulator.py               Source of three virtual signals
├── tests/
│   └── test_protocol.py           Tests of the codec and recovery
├── PROTOCOL.md                    Binary specification
└── MICROCONTROLLER_INTEGRATION.md Guide to implement the transmitter
```

## Validation

```bash
python -m unittest discover -s tests -v
```

The protocol tests need no external dependencies. They cover the known CRC
vector, COBS both ways, multichannel serialization, fragmented reception, the
reference vector of `0x06`, interleaved messages, recovery after corruption, and
rejection of inconsistent lengths or dimensions. The tests of the window and the
settings need PyQt6 and pyqtgraph.

## Verification screenshots

The screenshots generated without hardware are in
[`screenshots/`](screenshots/). They cover disconnected, connecting, acquiring,
paused, frozen data, device disconnection, frequency out of range and packet
loss.

## Known limitations

- Samples are not saved to files.
- `MSG_STATUS`, `MSG_CONFIG` and `MSG_ERROR` are not implemented yet.
- The interleaved logical order does not correct the physical phase shift
  between channels of a multiplexed ADC.
- The simulator generates three channels to show the interface; the instrument
  uses two, voltage and current.
- With `MSG_POWER_MEASUREMENTS` version 1 frames, Q1, N and D are shown without
  a value. The interface does not deduce them from P and S.
- Q1, N and D were checked only with synthetic signals. The sign of Q1 is
  provisional until the phase between channels is calibrated.

## License and third-party notices

The desktop viewer (`software/uart_adc_viewer/`) is licensed under **GNU
GPL-3.0** ([`LICENSE`](LICENSE)) because it uses `PyQt6`. The external
dependencies are listed in
[`../../THIRD_PARTY_NOTICES.md`](../../THIRD_PARTY_NOTICES.md). The rest of the
repository (firmware, hardware and documentation) keeps the license given in
[`../../LICENSE`](../../LICENSE). Both texts can also be read with the button
**Licencia y avisos** (*License and notices*) of the main window.
