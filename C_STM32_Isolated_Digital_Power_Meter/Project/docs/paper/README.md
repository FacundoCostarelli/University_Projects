# Paper del medidor de potencia

## Archivos

- [`power_meter_paper.tex`](power_meter_paper.tex): manuscrito en formato `IEEEtran[journal]` finalizado al **11/12/2026** (sin marcadores `\pendiente` ni recuadros reservados vacíos), con la calibración del 30/11/2026 (tensión `0V1`–`100V`, corriente `100A_1V` y fase Etapa A en `100V`), validación sostenida de 30 min del 01/12/2026 (`#14`), contraste experimental Etapa B del 03/12/2026 frente al Fluke 435-II (`|E_n(P)| ≤ 0,06`, `|E_n(FP)| ≤ 0,39`), campaña operativa en el generador undimotriz del 10/12/2026, costo real/BOM RoHS 3 (`USD 132–134`), encuadre normativo/ODS, **7 tablas** (incluyendo benchmarking) y **25 referencias IEEE verificadas**.
- [`power_meter_paper.pdf`](power_meter_paper.pdf): versión compilada final (`16` páginas, Overleaf `pdfTeX 1.40.29 / TeX Live 2026`), `%PDF-1.5` sin cifrado, `31/31` fuentes embebidas (`0` Type 3 y `0` sin embeber), `0` referencias rotas (`??`/`[?]`) y SHA-256 `8b04d4ca4f4cc344d791282dc40325cabb5d3953e7011688e18eff8ce94c0d81`.
- **English version:** [`ENG_power_meter_paper.tex`](ENG_power_meter_paper.tex) / [`ENG_power_meter_paper.pdf`](ENG_power_meter_paper.pdf) (15 pages), with the figures of [`figures/en/`](figures/en/) (`python tools/generate_paper_figures.py --lang en`).
- [`figures/README.md`](figures/README.md): catálogo completo de las **9 figuras y gráficos** (`fig01` a `fig09`, todos generados/listos e insertados mediante `\espaciofigura`).
- [`template/bare_jrnl.tex`](template/bare_jrnl.tex): plantilla IEEEtran original, conservada sin modificaciones.
- [`PLAN-PAPER-OVERLEAF.md`](PLAN-PAPER-OVERLEAF.md): pasos de trabajo, validación y cierre del paper usando Overleaf o compilación local.
- [Referencias técnicas](../references/ieee-power-meter-references.md): fuentes bibliográficas y documentación técnica seleccionada.
- [Bibliografía descargada](../papers/README.md): catálogo local de PDFs académicos, biblioteca undimotriz, normas JCGM y notas de aplicación.

## Compilación local y auditoría

El repositorio incluye [`tools/build_paper.py`](../../tools/build_paper.py) para auditar y compilar el manuscrito localmente sin ensuciar `docs/paper/` con archivos auxiliares (`.aux`, `.log`, `.out`):

```bash
python tools/build_paper.py --check            # Audita resumen <= 250 palabras, llaves, citas IEEE y referencias (sin LaTeX)
python tools/build_paper.py --info             # Verifica si pdflatex está instalado en la PC
python tools/build_paper.py                    # Compila docs/paper/power_meter_paper.pdf (2-3 pasadas en build/latex/)
python tools/build_paper.py --figures          # Regenera figuras vectoriales y compila el PDF del paper
python tools/build_paper.py --target all       # Audita/compila el paper y los manuales de docs/manuals/
```

Requiere `pdflatex` (`MiKTeX`, `TeX Live` o `TinyTeX`) únicamente para generar el `.pdf`; si no está instalado en la PC, `--check` funciona con Python estándar y la compilación a PDF puede hacerse en Overleaf.

Las figuras vectoriales generadas con [`tools/generate_paper_figures.py`](../../tools/generate_paper_figures.py) exportan en `%PDF-1.4` con `pdf.fonttype = 42` (`0` fuentes Type 3 y `0` fuentes sin embeber), cumpliendo los criterios técnicos base de **IEEE PDF eXpress** (la conformidad final se valida sobre el PDF completo compilado en Overleaf). La conversión a `PDF/A-2b` solo aplica si el trabajo se deposita en un repositorio institucional (por ejemplo, RIA-UTN).

## Alcance editorial

El paper describe el instrumento **monofásico** de tensión y corriente.
El hardware fabricado corresponde a R01. R02 es eléctricamente equivalente y
solamente renombra hojas y redes del esquemático; no debe presentarse como una
nueva fabricación.

No se deben afirmar como resultados acreditados (se mantienen explicitados como líneas futuras o límites de alcance en el manuscrito):

- ensayo inductivo a $\mathrm{FP} \approx 0{,}5$ con $N_F$ multiplicado (no disponible en el banco del 03/12/2026) y barrido en frecuencia ($50\,\text{Hz}\text{--}2{,}5\,\text{kHz}$) de la AFE/`U11A`, más foto legible de la etiqueta `SCT013-100`;
- ensayo de rigidez y distancias de aislamiento eléctrico, certificación IEC 61000-4-7 / IEC 61000-4-30 / IEC 61010-1 y mejoras analógicas opcionales (retrabajo `R9` a $\approx 12\,\text{k}\Omega$, filtro RC pasivo en `PA0`/`PA1` y eventual ajuste de `U11A`);
- optimización $O(1)$ del FIR (#40) y evolución trifásica para el laboratorio undimotriz.

Las secciones, figuras y tablas del manuscrito consolidan lo acreditado hasta el 11/12/2026 (verificaciones placa/host, B4/B10/B13, calibración V/I/Fase A 30/11, corrida sostenida 30 min 01/12, Etapa B 03/12 con cargas reales, campaña operativa undimotriz 10/12, presupuesto GUM y BOM RoHS 3) diferenciándolo explícitamente de los alcances no ensayados.
