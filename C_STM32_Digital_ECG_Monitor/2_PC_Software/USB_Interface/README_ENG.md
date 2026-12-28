# USB Interface of the ECG Monitor (TD II – UTN FRBA)

**English** | [Español](LEEME.md)

Two uses in the same window:

- **Live:** it shows on the PC, in real time, the ECG and the parameters that the
  device shows on its screen. The device is connected through its own USB (USB OTG
  FS, full speed) and Windows sees it as an **HID device** (Human Interface Device),
  without installing drivers and without creating a COM port.
- **File:** it opens the records saved by the device on the microSD (`ECG_nnnn.CSV`)
  or by the interface on the PC, to review them (section 4).

The texts of the window are in Spanish; here they are quoted with their meaning.

![Interface in demo mode](captura_demo.png)

## 1. Installation (only once)

Python 3.10 or later. In a terminal, inside this folder:

```
pip install -r requirements.txt
```

## 2. Use

```
python ecg_monitor_usb.py
```

1. Connect the USB cable of the device to the PC (see the wiring below).
2. In **Equipo** (device), `ECG TD2 UTN FRBA (HID 0483:5750)` appears. If it does not appear, press **↻**.
3. Press **Conectar** (connect). The trace moves to the left and the panel is updated 10 times per second.
4. **● Grabar CSV** (record CSV) saves what is received in `registros_pc/ECG_PC_<date>_<time>.csv`.

Other ways to start:

```
python ecg_monitor_usb.py --conectar                        connects directly
python ecg_monitor_usb.py --archivo F:\ECG_0005.CSV         opens a microSD record
python ecg_monitor_usb.py --archivo F:\ECG_0005.CSV --desde 120    from second 120
python ecg_monitor_usb.py --demo                            without the board: simulates the USB data with ECG_0003.CSV
```

## 3. What it shows

| Area | Content |
|---|---|
| Plot | Last 5 s of ECG in mV on ECG paper (large square 0.2 s × 0.5 mV). Red triangles = R waves detected by the device. |
| Status | OK, RUIDO (noise), LEAD OFF, APAGADO (off) or heart rate alarm (FC BAJA low / FC ALTA high), like the header of the device. |
| Parameters | FC (heart rate), R-R, QRS, R wave and VAR with their normal range and NORMAL / ALTO (high) / BAJO (low). Without a reliable signal they show `---`. |
| Bottom | Lines received, lines with errors and lost blocks (they must stay at 0). |

The **Invertir** (invert) box flips the trace if the electrodes are swapped.

## 4. Viewing the microSD records

![microSD record open](captura_archivo.png)

1. Stop the recording on the device (MENÚ > GRABAR = NO, or APAGAR) so that the file
   is closed, take out the microSD and put it in the card reader of the PC.
2. **Abrir archivo SD…** (open SD file): the dialog starts directly on the card if it
   finds `ECG_*.CSV` files on a removable drive. It also opens the `ECG_PC_*.csv` files
   of `registros_pc` and the old records (without `sqi` or with `adc`).
3. Controls:

| Control | What it does |
|---|---|
| **▶ Reproducir / ❚❚ Pausa** (play / pause) | Plays the record as if it were live. It stops at the end; ▶ starts it again. |
| **Velocidad** (speed) | x1 (real time), x2, x5 or x10. |
| **◀ 5 s / 5 s ▶** | Goes back or forward one window. |
| **◀ Evento / Evento ▶** (event) | Centers the previous or next event marked with MARCAR EVENTO in the menu (dotted yellow line). |
| Bar | Drag or click to go to any moment. The clock shows position / duration. |
| Trend (lower plot) | Heart rate of the whole record, one point per second, with the normal 60–100 bpm band in green and the events in yellow. Click to go to that moment. The white line is the cursor. |
| **✕ Cerrar archivo** (close file) | Returns to live mode. |

The **cursor** is the right edge of the ECG plot: the panel shows the values that the
device had at that instant (heart rate, R-R, QRS and R wave come from the file; VAR R-R
is computed on the PC with the last 6 R waves, like the device does).

Above the panel is the summary of the record: duration, events, mean / minimum / maximum
heart rate, percentage of reliable signal, beats and the **noise index**.

### Noise index

It is the typical variation of the signal between one sample and the next, in µV (median
of the deviations, only with a reliable signal: the QRS complexes hardly affect it). It is
used to **compare records**, for example with and without the USB cable to the PC, or with
new and used electrodes. Always compare with the same filter (FIR or IIR), because the
filter changes how much noise passes. Measured values: `ECG_0003` 8.4 µV (without USB); PC
records of December 15: 4.7 to 13.1 µV (with USB).

## 5. Protocol

The device is a vendor-defined HID (usage page 0xFF00), with VID 0483 and PID 5750. It
sends 64-byte reports, which the PC polls every 1 ms:

| Byte | Content |
|---|---|
| 0 | Number of valid text bytes (1 to 62). |
| 1 | Report number (0 to 255, cyclic). If it jumps, a report was lost and the current line is dropped. |
| 2 to 63 | Text, padded with zeros. |

The text of consecutive reports forms lines, one per message, ended in CR LF. Every
100 ms the device sends (in 3 to 6 reports):

| Line | Content |
|---|---|
| `E,<base>,<v0>,…,<v24>` | 25 samples of filtered ECG in counts (250 Hz; 1365 counts = 1 mV). `base` = number of the first sample: if it jumps, blocks were lost. |
| `P,<fc>,<rr>,<qrs>,<r>,<var>,<reg>,<sqi>,<cc>,<lead>,<med>,<pausa>,<rec>,<alarma>,<filtro>` | Parameters of the screen. `r` in hundredths of mV; the other fields are 0/1 (see `Core/Inc/ecg_usb.h`). |
| `B,<r>` | New valid beat: sample number of the R wave. |
| `I,ECG_TD2,1,250,1365` | Identification (every 2 s): protocol version, sampling rate and scale. |

As there is no COM port, a serial terminal (PuTTY, Arduino monitor) does not see this USB:
the data are read with this interface or with any program that uses HID.

## 6. Wiring the USB to the board

| USB cable | Typical color | Nucleo-F446RE |
|---|---|---|
| D+ | green | **PA12** – CN10 pin 12 |
| D− | white | **PA11** – CN10 pin 14 |
| GND | black | **GND** – CN10 pin 9 |
| +5 V (VBUS) | red | **not connected** (insulate it) |

The board is still powered by the ST-LINK USB: if the +5 V of the second cable were also
connected, there would be two 5 V sources in parallel. D+ and D− must be short wires (less
than 15 cm) and, if possible, twisted together.

## 7. Common problems

| Symptom | Probable cause |
|---|---|
| The `ECG TD2` device does not appear | D+ and D− swapped, GND missing, or the board has the previous firmware (with COM port). |
| Windows says "Unknown USB device" | Inaccurate USB clock: on the device, MENÚ > DIAGNÓSTICO must say `RELOJ HSE ST-LINK`. If it says `HSI INTERNO`, the board is not receiving the 8 MHz from the ST-LINK. |
| "Falta hidapi" (hidapi is missing) when connecting | Install it with `pip install hidapi`. If the package `hid` is installed, remove it: it uses the same name. |
| The panel shows `---` | The device does not have a reliable signal (same criterion as its screen). |
| "bloques perdidos" (lost blocks) increases | The PC is not reading in time (another heavy program); it does not affect the device. |
| The microSD file does not open or its last seconds are missing | The card was removed while recording: the device saves every 1 s, so at most the last second is lost. A cut row at the end is discarded automatically. |
| The trace on the PC looks noisier than on the device | The PC shows 5 s in a row, including the baseline between beats; the device screen shows one beat. For a real comparison, use the noise index (section 4). |
