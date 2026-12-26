# Antecedente supersedido — AGENTS.md

Copia previa a la conciliación integral del 2026-09-05. Sus estados y planes no son vigentes; consultar los archivos de la raíz. Se conserva para trazabilidad histórica.

## Actualización vigente — 2026-09-05

Entrega 2026 **monofásica** (tensión + corriente). Trifásico: posible ampliación para 2027, sin compromiso. Existen hardware R01, firmware STM32 con CMSIS-DSP y software de PC; consultar el estado verificado y pendientes. Las afirmaciones de estado anteriores que contradigan ese relevamiento quedan supersedidas y se conservan como antecedentes. `firmware/host/` continúa siendo exclusivo de Linux; el proyecto ARM está en `firmware/stm32-f446re-power-meter/`.

---

# AGENTS.md — Power Meter (Precision Wattmeter with Galvanic Isolation)

Electronics project: **Medidas I (R4053)** — Group #5 — UTN. Academic delivery: **30 Nov 2026**.

---

## Build

- `make` from `firmware/host/` compiles for **host** (Linux/gcc + `-lm`), **not** for STM32. `SRC_DIR` is empty — `find` picks up all `.c` recursively from the Makefile directory. Used for DSP algorithm prototyping on PC.
- The directory was formerly named `stm32/` (now `host/`) but currently **only contains host code**. STM32 firmware (arm-none-eabi-gcc + CMSIS-DSP) is not yet configured — see `dsp.md` for target flags: `-mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard`.
- A separate ARM Makefile / STM32CubeIDE project needs to be created (task created in ClickUp: "Configurar toolchain ARM").

## Firmware architecture

- **Layered**: Application → Power/THD/Frequency APIs → DSP wrappers → CMSIS-DSP → Cortex-M4F
- **Rule**: app code must NOT call `arm_*` functions directly. Only DSP wrappers may use CMSIS-DSP.
- **Current state**: all DSP code in `firmware/host/` is **host-only** (Linux/gcc). The layered architecture with CMSIS-DSP is the target design, not yet implemented.
- `firmware/host/dsp/` modules: `power_calc`, `rms`, `thd`, `signal_processing`, `frequency` (zero-crossing), `fft` (stub), `filters` (stub), `signal_processing`
- `calibration/` has `init`, `apply`, `save`/`load` (stubs — return error). Move to persistent storage later.
- `utils/` is stub.
- No test framework. Validation is via `main.c` + `printf` output after `make && ./bin/app`.

## Hardware signal chain

**Protection (varistors/TVS) → Resistive divider → IL300 linear optocoupler (optical feedback servo) → Level shifter → Anti-aliasing filter (2nd order) → ADC → MCU**

- Core sensor: **Vishay IL300** with OP07 op-amps. Not a standard optocoupler — uses optical feedback for linearity.
- Reference instrument: **Fluke 435-II Power Quality and Energy Analyzer** (not Fluke 43B, not Norma 5000).
- Voltage channel prototype: `hardware/analog-front-end/IL300_Isolated_AFE_Proto_R00/` — **functional** (KiCad + LTspice validated).
- Current sensing: evaluating **ACS712** / **ACS756** (ACS37800 eval board exists but not the selected sensor).
- Final three-phase PCB: pending — will integrate 3 voltage channels + 3 current channels + isolated power supplies.

## Project stages (ClickUp)

| Etapa | Description | Status |
|-------|-------------|--------|
| **1 – Acondicionamiento** | Resistive divider, level shifter, anti-aliasing filter | ✅ Prototype done |
| **2 – Aislación** | IL300 isolation, current sensing, isolated PSU | ✅ Voltage channel done / 🔄 Current sensor TBD |
| **3 – DSP/STM32** | Host algorithms → CMSIS-DSP migration, ARM toolchain | ⚠️ Algos OK on host, need CMSIS-DSP + FPU flags |
| **4 – Display/Carcasa** | Display, enclosure, 3D printing | 📋 Not started |
| **Validación** | Fluke 435-II comparison, error estimation | 📋 Not started |

## Project conventions

- **Language**: code in English, **docs/comments in Spanish** (mandatory — UTN course rule).
- **C style guide**: See `AGENTS.md` below (C Style Guide section). Enforced conventions:
  - snake_case for variables, functions, filenames
  - UPPER_CASE for macros and enum values
  - PascalCase for typedefs, structs, enums
  - `int *p` pointer style (star next to variable)
  - Braces on their own line (Allman style)
  - Doxygen `/*! @brief ... */` blocks on every file header and every function declaration
  - Header guards: `POWERMETER_PATH_FILE_H_`
  - `#include` in `.c` files only, not in `.h` (unless strictly required for types)
  - Variables declared at top of function, no mixed initialization
  - No magic numbers — use `#define` constants
  - No global variables
  - Functions under 40 lines, single responsibility
  - `sizeof(variable)` preferred over `sizeof(type)`
- **KiCad backups ignored** via `.gitignore` (`*-backup.*`). `fp-lib-table`, `sym-lib-table` also ignored.
- **LTspice simulation outputs** (`.raw`, `.log`) ignored.
- **Purchasing data**: `invoices/` and `*confidential*` files are excluded from git.
- **Measurements** raw/processed `.csv`, `.dat`, `.bin` are ignored (large data).

## Implementation state

| Module | Host (gcc) | CMSIS-DSP / STM32 | ClickUp status |
|--------|-----------|-------------------|----------------|
| `rms` (Vrms) | ✅ Complete | ⚠️ Needs `arm_rms_f32` migration | update required |
| `thd` | ✅ Complete | ⚠️ Blocked by FFT stub + CMSIS-DSP | update required |
| `power_calc` (P/Q/S) | ✅ Complete | ⚠️ Needs `arm_dot_prod_f32` for P; D not implemented | update required |
| `frequency` (zero-crossing) | ✅ Complete | ✅ No CMSIS equivalent (keep own) | update required (toolchain) |
| `signal_processing` (DC offset) | ✅ Complete | ⚠️ Optional: migrate to `arm_mean_f32` | — |
| `calibration` | ⚠️ Init/apply done; save/load stubs | ❌ Needs persistent storage | — |
| `fft` | ❌ Stub (empty) | ❌ Must implement with `arm_rfft_fast_f32` | to do |
| `filters` | ❌ Stub (foo only) | ❌ Must implement with `arm_fir_f32` / `arm_biquad` | to do |
| `utils` | ❌ Stub (foo only) | ❌ Needs real utilities | — |
| ADC + DMA, timer trigger, UART | ❌ Not started | ❌ Requires STM32 HAL | to do / planning |

## Next steps (from current project plan)

**Phase 1 — Toolchain & CMSIS-DSP (blocking)**
1. Configure ARM toolchain (`arm-none-eabi-gcc`, linker script, startup) — task created in ClickUp
2. Add CMSIS-DSP to build (`-mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard`)
3. Migrate `rms` → `arm_rms_f32`, `power_calc` → `arm_dot_prod_f32`

**Phase 2 — Remaining DSP**
4. Implement `fft/` with `arm_rfft_fast_f32` (unblocks THD)
5. Implement `filters/` with `arm_fir_f32` / `arm_biquad_cascade_df1_f32`
6. Complete `calibration_save` / `calibration_load` for persistent storage

**Phase 3 — Hardware integration**
7. Define current sensor (ACS712/ACS756) and design conditioning circuit
8. Design final three-phase PCB (3× voltage + 3× current + isolated PSUs)
9. ADC + DMA circular buffer with timer trigger
10. UART streaming + Python plotting

**Phase 4 — Validation**
11. Fluke 435-II comparison and error estimation

## Key files

- `firmware/host/dsp.md` — CMSIS-DSP migration guide & architecture decisions
- `firmware/host/estado.md` — Detailed module-by-module status
- `docs/reports/UTN_Academic_Project_Preliminary_Report_ME1_2026.pdf` — Preliminary report
- `firmware/host/main.c` — DSP test harness (compile with `make` on host)
- `hardware/analog-front-end/IL300_Isolated_AFE_Proto_R00/` — KiCad prototype (voltage channel, functional)
- `hardware/analog-front-end/simulations/TP Medidas.asc` — LTspice simulation of IL300 AFE
- `firmware/acs37800-benchmark/` — Arduino test for ACS37800 sensor (evaluation only)

## Design principles

- Accuracy is preferred over execution speed.
- Measurement traceability is more important than optimization.
- Floating-point arithmetic (float32) is the default unless otherwise justified.
- Every DSP algorithm must be independently testable on the host before STM32 integration.
- Hardware and firmware must remain modular to allow sensor replacement without major software changes.
- Keep analog and digital responsibilities clearly separated.

## Documentation rules

- Every important design decision must be documented.
- Never remove historical design decisions; mark them as superseded if needed.
- Datasheets are the primary source of truth.
- Academic reports and README must remain synchronized with the implementation.

## Engineering guidelines

- Prefer simple, deterministic algorithms over complex optimizations.
- Avoid dynamic memory allocation in embedded code.
- Minimize interrupt execution time.
- Validate every measurement algorithm using recorded datasets before deployment.
- Every new feature should include a validation procedure.

## Measurement philosophy

The objective of this project is not only to acquire signals but to obtain accurate, repeatable and traceable electrical measurements.

Every hardware and software modification should be evaluated considering its impact on:

- Accuracy
- Precision
- Linearity
- Noise
- Bandwidth
- Phase shift
- Measurement uncertainty

## Future scalability

The architecture should support future expansion, including:

- Additional voltage/current channels
- Alternative current sensors (Hall, shunt, Rogowski, etc.)
- Higher-resolution ADCs
- Ethernet or USB communication
- Real-time visualization software
- Automatic calibration

## MCP tools available

This project uses MCP servers to extend agent capabilities:

### ClickUp (`clickup_*` tools)
Used to read and update project tasks, checklists, documents, and dependencies. Always check ClickUp before making status claims — the project board is the source of truth for:
- Task statuses (to do / in progress / update required / complete)
- Stage assignments (Etapa 1–4, Validación)
- Technical decisions (documented in "Decisiones técnicas")
- Dependencies between tasks

When asked about project progress, first search ClickUp with `clickup_clickup_search`.

### Context7 (`context7_resolve-library-id`, `context7_query-docs`)
Use whenever the user asks about a library, framework, SDK, API, CLI tool, or cloud service — even well-known ones like CMSIS-DSP, STM32 HAL, KiCad, LTspice, or ARM GCC. This includes API syntax, configuration, version migration, library-specific debugging, setup instructions, and CLI tool usage. Use even when you think you know the answer — training data may not reflect recent changes.

### Web Search (`websearch`)
Use for general technical research: component datasheets, application notes, comparison between microcontrollers or sensors, electronics design patterns, and standards (e.g., IEEE 1459 for power measurements). This is a general web search — not tied to any specific provider.

## Code acceptance criteria

New code should satisfy the following requirements:

- Compiles without warnings.
- Has a single, well-defined responsibility.
- Includes Doxygen documentation.
- Can be tested independently whenever possible.
- Does not reduce measurement accuracy.
- Preserves portability between host and STM32 builds.