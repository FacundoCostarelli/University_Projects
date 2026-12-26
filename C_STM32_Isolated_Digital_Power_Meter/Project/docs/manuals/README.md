# Manuales del vatímetro monofásico

Documentación en LaTeX y PDF generada para la entrega del prototipo (Medidas Electrónicas I — R4053, Grupo 5, UTN FRBA).

## Documentos incluidos

| Documento | Versión PDF | Fuente `.tex` local | Descripción | Fuente / PDF |
|---|---|---|---|---|
| **Manual de usuario** | `1.0` (dic. 2026, 12 págs.) | `1.0` (dic. 2026) | Entrega post-calibración y ensayos de banco/campo: reglas de seguridad, conexión, selección manual de escalas (0,1 / 1 / 10 / 100 V de pico), lectura de las 3 páginas TFT, visor en PC, puente `JP5` y solución de problemas. | [`.tex`](manual_usuario_vatimetro.tex) / [`.pdf`](manual_usuario_vatimetro.pdf) |
| **Manual comercial** | `1.0` (dic. 2026, 11 págs.) | `1.0` (dic. 2026) | Presentación del producto, segmentos de mercado, benchmarking competitivo (con `Yokogawa WT310E` y analizadores comerciales), FODA, marco normativo y análisis económico actualizado (costeo variable, VAN, TIR, punto de equilibrio y sensibilidad). | [`.tex`](manual_comercial_vatimetro.tex) / [`.pdf`](manual_comercial_vatimetro.pdf) |
| **Manual reservado interno** | `1.0` (dic. 2026, 17 págs.) | `1.0` (dic. 2026) | Diseño *as-built*, hardware AFE R01/R02, cadena de ganancia y resolución, firmware, calibración del 30/11/2026, presupuesto de incertidumbre expandida (JCGM 100 / GUM y Monte Carlo), gabinete PETG, mantenimiento y pendientes. | [`.tex`](manual_reservado_interno_vatimetro.tex) / [`.pdf`](manual_reservado_interno_vatimetro.pdf) |

## English versions

| Document | Source / PDF |
|---|---|
| **User manual** (12 pages) | [`.tex`](ENG_user_manual_power_meter.tex) / [`.pdf`](ENG_user_manual_power_meter.pdf) |
| **Commercial manual** (11 pages) | [`.tex`](ENG_commercial_manual_power_meter.tex) / [`.pdf`](ENG_commercial_manual_power_meter.pdf) |
| **Internal technical manual** (17 pages) | [`.tex`](ENG_internal_technical_manual_power_meter.tex) / [`.pdf`](ENG_internal_technical_manual_power_meter.pdf) |

> **Nota de sincronización (13/12/2026):** los tres `.pdf` y sus fuentes `.tex` locales están sincronizados en versión `1.0` (diciembre de 2026).

## Compilación

Cada documento se compila ejecutando `pdflatex` dos veces desde esta carpeta para generar la tabla de contenidos y las referencias cruzadas:

```bash
pdflatex manual_usuario_vatimetro.tex
pdflatex manual_usuario_vatimetro.tex
```

> **Nota sobre la carátula:** los archivos `.tex` buscan opcionalmente `img/logo_utnba.png` (y en el comentario de cabecera mencionan `img/encabezado_utnba.png`). Como la carpeta `img/` no se encuentra en el repositorio, `\IfFileExists{img/logo_utnba.png}` aplica automáticamente el respaldo textual **`UTN.BA`**, por lo que compilan sin errores aun sin esa imagen.
