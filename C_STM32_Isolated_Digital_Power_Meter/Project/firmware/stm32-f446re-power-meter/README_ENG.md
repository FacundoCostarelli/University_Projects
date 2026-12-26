# STM32F446RE: ADC acquisition by DMA and UART streaming

**English** | [Español](README.md)

Firmware that acquires two analog channels, V and I, at 10 kpairs/s on a
NUCLEO-F446RE and sends blocks of samples through USART2. Each block is
serialized explicitly, protected with CRC-16/CCITT-FALSE, encoded with COBS and
ended with `0x00`.

> This document describes the base design of the firmware and keeps some dated
> notes. The current status of the whole instrument (dual ADC, calibration,
> validation) is in the [project README](../../README_ENG.md).

## Base configuration

| Parameter | Configuration |
|---|---|
| Microcontroller | STM32F446RE |
| Inputs | PA0/A0 (V), PA1/A1 (I) |
| Channels | 2, order V/I |
| Resolution | 12 bits |
| Frequency | 10,000 pairs/s, per channel |
| Samples per block | 128 pairs |
| ADC buffer | two halves of 128 pairs |
| UART | USART2 TX, 921600 baud, 8N1 |
| Protocol | little-endian + CRC16 + COBS + `0x00` |

```text
TIM2 TRGO at 10 kHz
        |
        v
ADC: PA0 (V) + PA1 (I)
        |
        v
DMA2 Stream 0, circular
  half A: 128 V/I pairs
  half B: 128 V/I pairs
        |
        v
queue of 3 stable blocks
        |
        v
main loop
  serialization -> CRC16 -> COBS -> 0x00
        |
        v
double UART buffer
        |
        v
USART2 TX with DMA1 Stream 6
```

## Connection

The voltage goes to `A0`/`PA0` and the current to `A1`/`PA1`. Both signals must
stay within the range of the board, normally between GND and 3.3 V.

USART2 uses `PA2` as TX and is connected to the virtual serial port of the
ST-LINK. UART reception is not used.

The TFT display uses `PA5`, `PA6`, `PA7`, `PB6`, `PC7` and `PA9`. The pages are
changed with an external changeover push button: NO on `PB8` (`D15`), NC on
`PB9` (`D14`) and the common to `GND`. `B1` (`PC13`) is not used. The full table
and diagram are in
[`docs/hardware/tft-ili9341-cableado.md`](../../docs/hardware/tft-ili9341-cableado.md)
(in Spanish). `PA5` is no longer available as `LD2`.

Serial port settings on the computer:

```text
Baud:         921600
Bits:         8
Parity:       none
Stop bits:    1
Flow control: none
```

The stream is binary. Do not expect readable text in a terminal.

## Acquisition

TIM2 receives an 84 MHz clock and is configured with:

```text
prescaler = 83
period    = 99

84 MHz / ((83 + 1) * (99 + 1)) = 10,000 Hz
```

Each update event generates a TRGO that triggers the ADC. The ADC uses 12 bits,
right alignment and a sample time of 84 cycles per channel.

TIM2 is configured directly with registers because the generated project does not
include the HAL TIM module. The ADC, both DMAs, the UART, the callbacks and the
interrupts use HAL.

The ADC with DMA starts before TIM2 is enabled. The DMA is circular and calls a
callback at the end of each half:

- `HAL_ADC_ConvHalfCpltCallback()` copies the first 128 pairs.
- `HAL_ADC_ConvCpltCallback()` copies the second 128 pairs.

The callbacks copy the completed half to a fixed queue of three blocks. The main
loop takes the oldest block, processes it and releases it explicitly, so it never
works on a region that the DMA may start to overwrite. If there is no free block,
the whole half is discarded, `queue_overruns` counts it, and the next block is
marked with `gap_before` (see `adc_acquisition_get_counters()`).

The callbacks do not calculate the CRC, run COBS or transmit. That work is done
outside the interrupt.

Each block has 128 V/I pairs and represents:

```text
128 / 10000 = 0.0128 s = 12,800 us
```

## Transmitted format

All the multibyte integers are little-endian.

| Offset | Size | Field | Current value |
|---:|---:|---|---:|
| 0 | 1 | `version` | 1 |
| 1 | 1 | `message_type` | `0x01` |
| 2 | 2 | `sequence` | counter modulo 65536 |
| 4 | 4 | `timestamp_us` | acquisition time |
| 8 | 4 | `sample_rate_hz` | 10000 |
| 12 | 2 | `samples_per_channel` | 128 |
| 14 | 1 | `channel_count` | 2 |
| 15 | 1 | `adc_bits` | 12 |
| 16 | 512 | samples | 256 interleaved `uint16_t` values |
| 528 | 2 | CRC | CRC-16/CCITT-FALSE |

```text
Header:         16 bytes
Samples:       512 bytes
CRC:             2 bytes
Raw total:     530 bytes
COBS buffer:   535 bytes reserved, delimiter included
```

The CRC covers the header and the samples:

```text
Polynomial: 0x1021
Initial:    0xFFFF
RefIn:      false
RefOut:     false
XorOut:     0x0000
```

At start-up the firmware checks the ASCII vector `123456789`. The result must be
`0x29B1`; otherwise it enters `Error_Handler()`.

After the CRC, COBS is applied and `0x00` is added. The delimiter is not part of
the CRC or of the encoded data. The detailed specification is in
[PROTOCOL.md](PROTOCOL.md) (in Spanish).

## Double transmission buffer

The UART uses two independent buffers. Each one goes through these states:

```text
FREE -> BUILDING -> READY -> TRANSMITTING -> FREE
```

The transmission starts with `HAL_UART_Transmit_DMA()`. When the DMA ends, the
USART2 IRQ waits for the physical end of the last byte, and
`HAL_UART_TxCpltCallback()` releases the buffer.

If both buffers are `READY`, the oldest block goes first. If there is no free
buffer when an ADC block arrives, the block is discarded and
`telemetry_dropped_frame_count` increases.

## Sequence, timestamp and diagnosis

- `sequence` increases for each logical frame, even when it is discarded because
  there is no UART buffer, so the receiver detects the loss.
- The first block has `timestamp_us = 0`.
- The time base is TIM5, free running at 1 MHz. With continuous acquisition each
  block adds 12,800 us. After a gap (full queue, ADC restart, stopped `TIM2` or
  debugger pause) the timestamp jumps by the measured time and the block is marked
  with `gap_before`. That block does not enter any measurement window
  (`measurement_window.c`).
- The timestamp is the time since the start of the acquisition, not calendar time
  or time since reset.
- `adc_acquisition_get_counters()` gives the blocks published, those discarded by
  a full queue, the ADC restarts and the gaps measured by TIM5.
- `telemetry_dropped_frame_count` counts frames without a UART buffer.

All this, plus the time of `process_adc_block()` measured with `DWT->CYCCNT`, is
sent once per second in `MSG_STATUS` (see `PROTOCOL.md`).

## Interrupts and DMA

All under `NVIC_PRIORITYGROUP_4`, set in `stm32f4xx_hal_msp.c`. With
`NVIC_PRIORITYGROUP_0` there are no preemption bits and the priorities would have
no nesting effect.

| Interrupt | Priority | Function |
|---|---|---|
| `DMA2_Stream0_IRQHandler` | 0 | half and end of the ADC buffer |
| `DMA1_Stream6_IRQHandler` | 1 | DMA transfer of USART2 TX |
| `USART2_IRQHandler` | 1 | physical end of the UART transmission |
| `DMA2_Stream3_IRQHandler` | 2 | DMA transfer of SPI1 TX to the display |
| `SPI1_IRQHandler` | 2 | errors of the display SPI |

The ADC DMA has the highest priority and can interrupt the telemetry and the
display, so the acquisition does not lose samples because of them. The page
button uses no interrupts: it is polled in the main loop.

`DMA2_Stream3_IRQHandler` is essential: the display driver waits for the end of
each transfer on `HAL_DMA_GetState()`, and without that interrupt the state never
leaves `HAL_DMA_STATE_BUSY`.

## Build

### Option A: STM32CubeIDE without a window on Windows (official)

```powershell
& "D:\ST\STM32CubeIDE_2.1.1\STM32CubeIDE\stm32cubeidec.exe" `
  --launcher.suppressErrors -nosplash `
  -data "$env:TEMP\cube_ws" `
  -application org.eclipse.cdt.managedbuilder.core.headlessbuild `
  -import "D:\Proyectos\power-meter\firmware\stm32-f446re-power-meter" `
  -build all
```

It generates `Debug/stm32-f446re-power-meter.elf` and
`Release/stm32-f446re-power-meter.elf`. Change the paths to those of your PC.

### Option B: native Linux / WSL

```bash
# From the project root, with arm-none-eabi-gcc
python3 docs/audits/evidence/2026-09-05/build_arm.py

# Or with make on the generated configuration
make -C Debug all -j4
```

### Tests on the host

All the C suites run together, from the project root, with:

```bash
python tools/build_firmware.py --test
```

Each one can also be built separately with GCC. For example:

```bash
gcc -std=c11 -Wall -Wextra -ICore/Inc \
  tests/test_calibration_record.c Core/Src/calibration_record.c \
  -lm -o /tmp/test_calibration_record
/tmp/test_calibration_record
```

The commands of the other suites are in the [Spanish version](README.md) and
work the same way.

- `test_signal_tools`: processing algorithms (`signal_tools`, `signal_processor`,
  CMSIS-DSP).
- `test_calibration_record`: serialization and CRC of the calibration record.
- `test_medidas_fmt`, `test_medidas_adaptador`, `test_tft_barras`: formatting,
  unit conversion, and scale and height of the harmonic bars.
- `test_tft_layout`: builds the page layer against `tests/host_stubs`, which
  replace the ILI9341 driver and the HAL and record which cells would be drawn. It
  checks that the three pages fit in 240×320, that no cell overlaps another one or
  a label, that full scale does not overflow any field, that invalid values are
  shown with dashes, that the partial redraw sends only what changed, and that the
  page change covers the content area exactly once in bounded stages. It also
  compares the bar area of page 3 pixel by pixel with a framebuffer.
- `test_page_button`: clean press, button held at start-up, bounces, the 200 ms
  minimum interval, slow transit, cut or shorted cable, recovery from the fault
  and `HAL_GetTick()` overflow.

## Main files

- `Core/Src/adc_acquisition.c`: ADC/TIM2 configuration, circular DMA buffer,
  callbacks and queue of stable blocks with explicit ownership.
- `Core/Src/signal_processor.c`: independent state, configuration, calibration and
  results per channel.
- `Core/Src/telemetry.c`: serialization, CRC, COBS and double UART buffer.
- `Core/Src/main.c`: coordination between acquisition, processing and telemetry.
- `Core/Src/stm32f4xx_hal_msp.c`: GPIO and configuration of both DMAs.
- `Core/Src/stm32f4xx_it.c`: DMA, USART2 and SPI1 handlers.
- `PROTOCOL.md`: specification of the protocol received by the viewer.

TFT display:

- `Core/Src/tft_platform.c`: SPI1, GPIO of the panel and the button, DMA2_Stream3
  and NVIC. All the display hardware is here, out of reach of a regeneration of
  the `.ioc`.
- `Core/Src/display_tft.c`: hooks of `display_adapter.c`, periodic task of the main
  loop and button reading.
- `Core/Src/page_button.c`: changeover push button (NO and NC): presses, bounces
  and cable faults. Does not include the HAL.
- `Core/Inc/medidas.h`: fixed-point data model of the instrument, with the
  validity of each field.
- `Core/Src/medidas_adaptador.c`: conversion of units and scales, and validity from
  the telemetry flags.
- `Core/Src/medidas_fmt.c`: signed fixed-point formatting, autoscale, dashes for
  invalid values and `#` for what does not fit.
- `Core/Src/tft_pantallas.c`: the three pages, the status bar and the page redraw
  in stages.
- `Core/Src/tft_ui.c`: fixed-width fields with partial redraw per character.
- `Core/Src/ili9341.c`, `ili9341_gfx.c`, `ili9341_font.c`: panel driver, graphic
  primitives and fonts.

## Signal processing tools

`Core/Inc/signal_tools.h` and `Core/Src/signal_tools.c` provide:

- linear calibration with gain and offset;
- RMS, mean and removal of the direct component;
- frequency estimation by rising zero crossings;
- harmonic extraction and THD of voltage and current;
- active, apparent and reactive power, and power factor.

The firmware accumulates 2000 pairs and sends the results with
`MSG_POWER_MEASUREMENTS` every 200 ms. This continuous window equals ten cycles of
a 50 Hz signal and avoids the variation of calculating on DMA blocks of only
12.8 ms. The frame also includes the DC levels and validity flags.

The calibration record is defined in `calibration_record.h/.c`: little-endian,
magic `PMCL`, format version, payload size, voltage and current gain and offset,
V/I phase delay in µs, ADC reference used, current range, flags and IEEE CRC-32.
The decoder rejects a wrong magic, version, size or CRC, and non-finite values. The
application provides the plausibility limits (`CalibrationLimits`).

The THD uses a 2048-point CMSIS-DSP RFFT on 2000 samples with Hann window and 48
zeros of padding. The full procedure and what is left to compare with
IEC 61000-4-7 are in
[`docs/specs/2026-09-29-metodo-thd.md`](docs/specs/2026-09-29-metodo-thd.md) (in
Spanish); conformity with the standard is not claimed.

## TFT screen

The 240×320 ILI9341 display shows the real quantities in three pages, changed with
the external button.

`Core/Src/display_adapter.c` keeps a coherent snapshot of the last measurement and
limits how often it is shown. `main.c` publishes each new measurement and calls the
adapter and the display task from the main loop; no screen function runs in an
interrupt.

```text
process_adc_block() -> display_adapter_publish() -> display_platform_present()
                                                          |
                             display_tft.c ---------------+
                             medidas_adaptador.c   units, scales and validity
                             medidas_fmt.c         signed fixed point
                                                          |
            tft_pantallas.c -> tft_ui.c -> ili9341_gfx.c -> ili9341.c -> HAL SPI
```

`display_platform_present()` does not touch the SPI: it converts the result and
publishes it, so it never blocks. It returns `false` during a page redraw, so that
the adapter tries again.

`display_tft_poll()`, called in each turn of the main loop, does all the work in
bounded time: it reads the button (a press counts when NO goes low with NC high),
advances one stage of the page redraw and refreshes the numbers at 4 Hz. If both
contacts are high or low for more than 250 ms, the button is in fault: it does not
change the page and the footer says so in red.

### Real time

The page change is the only large redraw: clearing the 240×286 content area takes
137,280 bytes by SPI, about 26 ms at 42 Mbit/s, and 32–34 ms with the labels and
the first fields. The main loop has only 38.4 ms before the three blocks of the ADC
queue are full.

For that reason `pantallas_siguiente()` does not draw: it marks the change as
pending and the loop completes it in stages of 1.15 ms at most, one per turn,
taking ADC blocks between them. With the refresh of the bar and the footer, the
maximum block per turn is 1.74 ms.

### Validity of the values

A value that cannot be guaranteed is never shown as a number: dashes are shown
instead. The status bar (`ADQ`, `CAL`, `SAT`, `CLP`, `PM`) comes from real
detectors. `SAT` shows dashes because there is no detector of analog front-end
saturation: turning it off would claim that there is no saturation.

The footer also shows the **active voltage range** (`Rango: 10V`), with `----` when
the switch position is not single and stable, and in **red** when the AC RMS exceeds
`0.95 · V_FS/√2` of the range, held for two seconds. The firmware evaluates that
threshold (`range_selector_is_over_range()`) and sends it in bit 12 of `flags`,
`MEAS_FLAG_VOLTAGE_OVER_RANGE`, so the screen and the viewer read the same flag.

**V and I are shown with the AC RMS** (`voltage_ac_rms_v` and `current_ac_rms_a`),
not the total. It is the same RMS used to calculate P, S and PF, so V · I = S and
P / S = PF match on the screen. The PC viewer shows both.

### CMSIS-DSP

The project includes a fixed copy of CMSIS-DSP 1.17.1 in `Drivers/CMSIS/DSP`, with
the official headers and only the kernels it needs:

| Project API | CMSIS-DSP kernel |
|---|---|
| `rms_calculate()` | `arm_rms_f32()` |
| `signal_calculate_dc_offset()` | `arm_mean_f32()` |
| `signal_remove_dc_offset()` | `arm_offset_f32()` |
| `power_calculate_active()` | `arm_dot_prod_f32()` |

`.cproject` adds the CMSIS-DSP paths, defines `ARM_MATH_CM4` and
`ARM_MATH_LOOPUNROLL`, and uses the FPU of the Cortex-M4F with the `hard` ABI. The
Apache-2.0 license and the exact version are in `Drivers/CMSIS/DSP/LICENSE` and
`Drivers/CMSIS/DSP/VERSION.txt`.

## Limitations and notes

- There is no detector of analog saturation: `alarma_sat` is always
  `MED_ALARMA_SIN_DETECTOR`.
- `PA5` cannot be used as `LD2`: the display uses it as `SPI1_SCK`.
- Regenerating with CubeMX: `hdma_usart2_tx`, `MX_DMA_Init()` and
  `HAL_ADC_MspInit/DeInit` are inside `USER CODE` blocks, so an accidental
  regeneration does not destroy the acquisition or the telemetry.
- Time base: the PLL uses **HSE Bypass** (8 MHz from the ST-LINK MCO, `PLLM=8`,
  `SYSCLK` of exactly 84 MHz), which avoids the ±1 % error of the HSI. If it fails,
  the firmware changes to the HSI, activates `MEAS_FLAG_CLOCK_HSI_FALLBACK` (bit 13)
  and `MEAS_FLAG_INVALID`, the screen shows the frequency with dashes and the viewer
  gives a warning.
- Page 3 shows the bars of current harmonics 2 to 15, cos φ1 and the crest factor of
  V and I. They are only on the screen: `MSG_POWER_MEASUREMENTS` stays in version 2.
