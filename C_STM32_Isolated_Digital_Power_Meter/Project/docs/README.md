# Documentación del proyecto

> Los enlaces a `github.com/ebelmonteutn/power-meter` (issues y pull requests) que aparecen en estas notas llevan al repositorio privado del grupo: solo los abre el equipo.

## Punto de entrada

- [Estado verificado y actualización posterior](status/2026-09-05-estado-proyecto.md).
- [Auditoría integral y evidencias](audits/2026-09-05-revision-integral-monofasica.md).
- [Conciliación de documentación R01](audits/2026-09-05-conciliacion-documental-r01.md).
- [Actualizaciones pendientes de ClickUp](audits/2026-09-05-clickup-pendiente.md).
- [Inventario de datasheets disponibles y faltantes](datasheets/README.md).
- [Definiciones de potencias adoptadas (IEEE Std 1459-2010)](references/definiciones_potencias_IEEE1459.md).
- [Encuadre normativo y compromisos DSP/hardware (IEEE 1459, IEC 61000-4-7/-4-30, IEC 61010-1, RoHS 3) — 11/12/2026](references/2026-12-11-encuadre-normativo.md).
- [Alineación con los ODS de la Agenda 2030 (ODS 7, 9, 12 y 4) — 11/12/2026](references/2026-12-11-ods-agenda-2030.md).
- [Certificados y declaraciones de cumplimiento de fabricantes (RoHS 3, REACH, UL/cUL/VDE, CE, ISO) — 11/12/2026](references/compliance/README.md).
- [Referencias para el paper del medidor en formato IEEE](references/ieee-power-meter-references.md).
- [Presentaciones de la materia](references/presentaciones-materia/README.md).
- [Bibliografía descargada para el paper](papers/README.md).
- [Estado vigente del proyecto — 28/09/2026](status/2026-09-28-estado-vigente.md).
- [Programación y smoke test de la NUCLEO-F446RE — 29/09/2026](audits/evidence/2026-09-29-programacion-nucleo-f446re.md).
- [Propuesta provisional de calibración de tensión y corriente — 29/09/2026](specs/2026-09-29-propuesta-calibracion-corriente-100a-1v.md).
- [Revisión de la incertidumbre de la primera entrega y presupuesto por canal — 28/11/2026](calibration/revision-incertidumbre-primera-entrega.md), con la [planilla de calibración contra el Fluke 435-II](calibration/planillas/planilla-calibracion-vatimetro-fluke-435II.xlsx), que genera `scripts/calibracion/generar_planilla.py`.
- [Carpeta de trabajo del paper](paper/README.md) y [PDF compilado final (16 páginas)](paper/power_meter_paper.pdf).
- [Manuales del equipo (usuario, comercial y reservado interno)](manuals/README.md).
- [Evidencia de ensayos de banco](testing/evidencia-banco/README.md).
- [Ensayos del laboratorio del 19/11/2026: B4, la cuadrada, B13, B10 y el diagnóstico con la AFE](status/2026-11-19-ensayos-laboratorio.md), con los scripts del análisis en [`audits/evidence/2026-11-19/`](audits/evidence/2026-11-19/).
- [Hoja de pruebas pendientes: B10 sin generador, el filtro RC, el ajuste de R10 y R8, y la calibración](testing/2026-11-28-hoja-pruebas-pendientes.md).
- [Guía de campo para mediciones en el generador undimotriz a escala (UTN FRBA Campus)](testing/2026-12-10-guia-campo-generador-undimotriz-campus.md), con la [planilla imprimible de campo](testing/planillas/planilla-mediciones-generador-undimotriz-campus.xlsx), generada por [`scripts/calibracion/generar_planilla_undimotriz.py`](../scripts/calibracion/generar_planilla_undimotriz.py).

## Informes originales

| Documento | Uso y vigencia |
|---|---|
| [Anteproyecto académico, 5 páginas](reports/UTN_Academic_Project_Preliminary_Report_ME1_2026.pdf) | Antecedente de objetivos, arquitectura IL300 y referencia Fluke 435-II. No acredita calibración ni describe por sí solo la implementación R01. |
| [Primera entrega, 48 páginas](reports/1era_Entrega_Proyecto_ME1_G5_2026.pdf) | Trabajo reportado hasta agosto de 2026, incluidos ensayos de tensión y TFT; ver conciliación para estados supersedidos. |
| [Primera entrega, versión 2 (29/11/2026)](reports/1era_Entrega_Proyecto_ME1_G5_2026_v2.pdf) (Word) | La primera entrega con los modelos revisados contra la R01 montada: atenuador, R9 y R10, signo, canal de corriente SCT013-100 y U11, y el modelo de medición e incertidumbre (§3.7). Lo marcado «(v2)» es lo nuevo. |
| [Informe final del proyecto, 144 páginas (diciembre de 2026)](reports/Informe_Final_Proyecto_ME1_G5_2026.pdf) (Word) | Consolida la primera entrega v2 con el modelo completo de cadena, presupuesto GUM verificado por Monte Carlo, calibración del 30/11/2026, validación sostenida del 01/12/2026, ensayos con cargas reales del 03/12/2026 y mediciones en el generador undimotriz del 10/12/2026. |
| [Documentación preliminar PCB R01](reports/Documentacion_Preliminar_PCB_R01.docx) | Configuración prevista, fabricación declarada, montaje y rework; contiene discrepancias abiertas con el diseño local. |

El 2026-09-05 se recibió otra copia del anteproyecto en la raíz, con el mismo nombre. Se comprobó igualdad byte por byte con la copia de `reports/`: 379565 bytes, SHA-256 `75cf7934fe390c661645037570bf0bde4180edab472a954f976f808db1ccc7d0`. No constituye una revisión nueva; la ruta documental de referencia sigue siendo `docs/reports/`. Por indicación del responsable, se eliminó el duplicado de la raíz tras verificar nuevamente su igualdad; se conserva el original idéntico en `reports/`.

## Dónde incorporar información

| Carpeta | Contenido |
|---|---|
| `reports/` | Entregas académicas y documentos técnicos emitidos, con sus originales |
| `manuals/` | Manuales de usuario, comercial y reservado interno (fuentes LaTeX y PDF) |
| `status/` | Relevamientos de estado, alcance y pendientes fechados |
| `audits/` | Revisiones, hallazgos, conciliaciones y evidencia de comprobaciones |
| `testing/` | Guías de ensayo y evidencia multimedia de banco (`testing/evidencia-banco/`) |
| `datasheets/` | Hojas de datos de componentes y placas |
| `references/` | Material técnico externo y diseños de referencia |
| `papers/` | Publicaciones de investigación |
| `history/` | Versiones y decisiones supersedidas, identificadas como antecedentes |

Los archivos de diseño y fabricación pertenecen a `hardware/`, el código embebido a `firmware/` y las aplicaciones de PC a `software/`. La documentación específica de un módulo puede permanecer junto a ese módulo; enlazarla desde aquí o desde el README principal cuando corresponda.

## Criterio para nuevas incorporaciones

Conservar el original y registrar fecha, autor o procedencia, revisión y subsistema cuando estén disponibles. Usar `AAAA-MM-DD-tema.md` para notas nuevas. Distinguir propuestas, decisiones confirmadas, implementación y mediciones. Una actualización documental no demuestra que se haya modificado o ensayado el hardware.

Relacionar cada documento relevante con el estado o la auditoría vigente. Cuando contradiga una fuente anterior, registrar la discrepancia y su resolución; conservar el antecedente. Para fabricación, identificar el paquete enviado y la revisión correspondiente; para ensayos, registrar configuración, procedimiento y resultados.

La primera entrega académica se trasladó de `status/` a `reports/` el 2026-09-05, conservando sus bytes y actualizando enlaces y manifiesto SHA-256. Los modelos SPICE `IL300.lib` e `IL300.txt` se trasladaron de `datasheets/` junto a la simulación que referencia `IL300.lib`, en `hardware/analog-front-end/simulations/`. Se conservaron ambas variantes originales y su codificación; no se ejecutó una simulación nueva.

Los datos crudos de medición y documentos de compra pueden quedar excluidos por `.gitignore`. Verificar su seguimiento antes de afirmar que están respaldados en Git; conservar trazabilidad de los datos externos sin publicar información confidencial.

## Incorporaciones documentales — 22/11/2026

Se integraron los aportes documentales únicos provenientes del paquete de trabajo de Facundo (descartando duplicados exactos por SHA-256, diferencias de fin de línea, salidas LTspice, revisiones anteriores de datasheets ya vigentes y videos `.mp4` de gran tamaño):

- **Informes y presentaciones (`reports/` y `reports/presentaciones/`):** versión en español del anteproyecto (`AnteProyecto - ME1 - 2026.pdf`/`.docx`), fuentes editables `.docx` de `PreProjectReport` y de la primera entrega (`1era_Entrega_Proyecto_ME1_G5_2026.docx`), y presentaciones (`Gemini_Vatímetro de Precisión (Extendido).pptx`, `V2_Final_Vatimetro_Undimotriz.pptx.pdf`).
- **Referencias técnicas y notas de aplicación (`references/`):** `00682D.pdf`, `00699b.pdf`, `00722a.pdf`, `Aislador analógico.pdf`, `Basics of Power MUX.pdf`, `IL 300 Appnote 1.pdf` y `Technical Article - Split Voltage Rail.pdf` (normalizados el 11/12/2026 según references/renombrados-2026-12-11.json).
- **Fotografías de montaje (`hardware/fotos/`):** 10 imágenes JPEG del 08/10 y 15/10/2026 (verificadas sin metadatos EXIF/GPS).
- **Documentación de compras:** resumen sin datos personales en [purchasing/resumen-compras.md](../purchasing/resumen-compras.md); los 4 comprobantes PDF originales se archivaron únicamente en `purchasing/invoices/`, ignorado por `.gitignore`.

## Reordenamiento documental — 26/11/2026

- **Manuales (`manuals/`):** se trasladaron desde la raíz `manual_usuario_vatimetro.{tex,pdf}`, `manual_comercial_vatimetro.{tex,pdf}` y `manual_reservado_interno_vatimetro.{tex,pdf}`.
- **Gabinete 3D (`../hardware/enclosure/`):** se movieron los archivos STL desde `casing/` (`gabinete_cuerpo_final.stl` y `gabinete_tapa_final.stl`).
- **Evidencia de ensayos de banco (`testing/evidencia-banco/`):** se trasladaron y normalizaron los 12 archivos multimedia únicos provenientes de `docs/bench_testing/`, y se eliminaron los 11 duplicados byte-a-byte exactos de `hardware/fotos/` y `datasheets/`.
- **Datasheet de osciloscopio (`datasheets/OWON_HDS1022M-I.pdf`):** se normalizó el nombre de `HDS1022M-I.pdf` y se registró en el inventario de hojas de datos.
- **Comprobantes de compras (`../purchasing/invoices/`):** se trasladaron fuera del árbol versionado los 6 archivos de `docs/reports/Presupuesto&FacturasCompras/` (carpeta ya excluida en `.gitignore`).

## Incorporación de evidencia de banco y campo — 10/12/2026

Se organizó el paquete `bench_testing.zip` dentro de [`testing/evidencia-banco/`](testing/evidencia-banco/README.md) en cuatro subcarpetas por campaña de ensayo, verificando integridad y duplicados mediante SHA-256 antes de eliminar el archivo comprimido de la raíz:

- **Archivos únicos incorporados (52 archivos; 34 JPEG y 18 MP4, ~170,7 MB):**
  - [`testing/evidencia-banco/01-carga-inductiva-amoladora/`](testing/evidencia-banco/README.md#1-carga-inductiva--amoladora-en-vacío-01-carga-inductiva-amoladora-9-archivos-7-jpeg--2-mp4) (7 JPEG + 2 MP4)
  - [`testing/evidencia-banco/02-carga-inductiva-bomba-vacio/`](testing/evidencia-banco/README.md#2-carga-inductiva--bomba-de-vacío-02-carga-inductiva-bomba-vacio-4-archivos-3-jpeg--1-mp4) (3 JPEG + 1 MP4)
  - [`testing/evidencia-banco/03-carga-capacitiva/`](testing/evidencia-banco/README.md#3-carga-capacitiva-03-carga-capacitiva-9-archivos-9-jpeg) (9 JPEG)
  - [`testing/evidencia-banco/04-generador-undimotriz/`](testing/evidencia-banco/README.md#4-generador-undimotriz-04-generador-undimotriz-30-archivos-únicos-15-jpeg--15-mp4) (15 JPEG + 15 MP4)
- **Duplicados descartados por SHA-256 (24 archivos):** 23 entradas de `EnsayosFuncionamiento/` y `HDS1022M-I.pdf` ya presentes en el repositorio (`testing/evidencia-banco/`, `hardware/fotos/` y `datasheets/OWON_HDS1022M-I.pdf`), más 1 duplicado interno (`50_MedicionNro4_..._Parte7.mp4` idéntico a `46_parametros_instantaneos_con_carga_pt6.mp4`).
- **Privacidad:** las 34 fotografías JPEG fueron verificadas sin metadatos EXIF ni GPS.

## Incorporaciones y reordenamiento documental — 11/12/2026

- **Hojas de datos de referencia comercial (`datasheets/`):** normalización de los 5 documentos únicos (verificados por SHA-256) de la familia **Yokogawa WT300E / WT310E / CT1000** usados como referencia de *benchmarking* comercial en el manual comercial, registrando el cambio en `datasheets/renombrados-2026-12-11.json` y [`datasheets/README.md`](datasheets/README.md).
- **Informe final académico (`reports/`):** incorporación de [`reports/Informe_Final_Proyecto_ME1_G5_2026.pdf`](reports/Informe_Final_Proyecto_ME1_G5_2026.pdf) (108 págs., SHA-256 `f062cd63234a06acc377e75945805bdd74b8add3ab1d4207dd47f8cefc269087`, renombrado desde `Informe_Final_Proyecto_ME1_G5_2026 (1).pdf`).
- **Manuales (`manuals/`):** actualización de los tres manuales PDF a versión `1.0` (diciembre de 2026) y sincronización de [`manuals/README.md`](manuals/README.md).
- **Paper IEEE (`paper/`):** archivado del PDF compilado final en [`paper/power_meter_paper.pdf`](paper/power_meter_paper.pdf) (16 págs., `%PDF-1.5`, `31/31` fuentes embebidas, `0` Type 3, SHA-256 `8b04d4ca4f4cc344d791282dc40325cabb5d3953e7011688e18eff8ce94c0d81`).

## Actualización documental — 13/12/2026

- **Informe final académico (`reports/`):** actualización a versión final de 144 páginas en [`reports/Informe_Final_Proyecto_ME1_G5_2026.pdf`](reports/Informe_Final_Proyecto_ME1_G5_2026.pdf) (SHA-256 `422a17b70b45dae1aec02ce43f869bdaf8594ea1fc72efc0be1c5686b9e3f60f`) junto con su fuente editable `reports/Informe_Final_Proyecto_ME1_G5_2026.docx`.
- **Manuales (`manuals/`):** actualización de los tres PDF finales (`manual_usuario_vatimetro.pdf`, 12 págs.; `manual_comercial_vatimetro.pdf`, 11 págs.; `manual_reservado_interno_vatimetro.pdf`, 17 págs.), enlace directo del manual de usuario desde el `README.md` raíz y sincronización de las tres fuentes `.tex` definitivas en versión `1.0` (diciembre de 2026).

## Presentación final — 27/12/2026

- **Nuevas:** `reports/presentaciones/Presentacion_Final_Vatimetro_2026` y `ENG_Final_Presentation_Power_Meter_2026`, en `.pptx` y `.pdf`. Resumen el informe final, los manuales y el artículo.
- **Presentación extendida:** se completaron con fotos del proyecto las diapositivas 27, 34 y 35, en los dos idiomas.
- **Eliminada:** `1er_Presentación_Vatimetro_2026.pptx`, que tenía una sola diapositiva en blanco.
- **Manual comercial:** el costo de materiales por equipo quedó en $405.017 (USD 245,46), igual que en el artículo.
