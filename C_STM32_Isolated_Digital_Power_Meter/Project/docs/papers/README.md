# Bibliografía descargada

> **Nota de publicación:** los documentos de terceros listados acá no se incluyen en esta copia, porque pertenecen a sus titulares.

Esta carpeta contiene copias locales de documentos utilizados como apoyo para
el paper y el banco de ensayos. Los nombres se normalizaron para indicar autor o
organismo, año y tema (conservando los nombres históricos ya enlazados en otros
documentos del repositorio).

## Estructura

- `academic/`: artículos académicos, congresos y trabajos finales
  de medidores de potencia/energía.
- `academic/undimotriz/`: artículos, informes y tesis
  de energía undimotriz y proyectos UTN asociados al banco de ensayos.
- `application-notes/`: notas de aplicación y tutoriales
  técnicos de fabricantes.
- `standards/`: documentos JCGM y referencias metrológicas.

## Artículos y trabajos en `academic/` (3 archivos)

| Archivo | Fuente / Año / Institución | Relevancia para el vatímetro | Notas técnicas |
|---|---|---|---|
| `Viciana-2018-OpenZmeter-low-cost-energy-smart-meter.pdf` | Viciana et al. (2018), *Sustainability* 10(11):4038 (MDPI) | **Referencia principal** (`OpenZmeter`) | Medidor monofásico abierto y analizador de calidad de energía (citado en el paper). |
| `Oliveira-2019-open-source-low-cost-PV-smart-meter.pdf` | Sánchez-Sutil et al. (2019), *Electronics* 8(8):878 (MDPI) | **Referencia principal** | Prototipo abierto de bajo costo calibrado para prosumidores FV (nombre histórico conservado por enlaces internos). |
| `Bustos-2019-medicion-potencia-inalambrico-trifasica-UTN-FRLP-CITTIE.pdf` | Bustos et al. (Sep. 2019), *CITTIE 2019*, UTN FRLP | **Alta** | Medidor trifásico (`ADE7758` + Arduino + ESP8266 + `SCT-013`) contrastado en laboratorio contra patrón **Landis & Gyr TVH4.322 Clase 0,2** y variador de fase: Tabla 1 a $\mathrm{FP}=1$ (error medio 1,3 %) y Tabla 2 a $\mathrm{FP}=0{,}5$ (error medio 3,8 % en $P$, máx. 7,1 %, y 3,3 % en $Q$). Documenta cómo el desfase sin compensar de los TI multiplica $>3\times$ el error en potencia activa. |

## Bibliografía undimotriz en `academic/undimotriz/` (19 archivos)

Procedencia institucional: **11 trabajos con autores de UTN FRBA + 1 informe CYTED co-autorado por UTN FRBA/FRCH**, **5 de otras regionales UTN** (`Baiocchi-2018`, `DeCristofaro-2018`, `Lifschitz-2023`, `Virla-2026`, `Barba-2026`) y **2 externos a UTN** (`Mosquera-2023` de UNLP y `PireCortes-2018` de Gijón). De esta carpeta, `Pelissero-2020`, `Pelissero-2019` y `CYTED-REMAR-2024` (además de `OpenZmeter`, `Sánchez-Sutil` y `Bustos-2019` en `academic/`) ya figuran citados en [`power_meter_paper.tex`](../paper/power_meter_paper.tex).

### Alta relevancia (Top 5 recomendados para contexto y banco UTN FRBA)

1. `Pelissero-2020-actualizacion-proyecto-undimotriz-UTN-FRBA.pdf` — Pelissero, Haim, Gallo y Tula (*Proyecciones*, vol. 18, n.º 2, oct. 2020). Síntesis integral del proyecto UTN FRBA: generador multipolo de imanes de neodimio, ensayos a escala 1:20 y 1:10 en el canal de olas del INA, obtención de tensión/corriente/potencia y escalado a 30 kW. **Referencia principal recomendada para citar.**
2. `Pelissero-2019-generador-electrico-UNDI-UTN-BA-analisis-oscilatorio.pdf` — Pelissero et al. (*Proyecciones*, vol. 17, n.º 2, oct. 2019). Análisis dinámico oscilatorio del prototipo UNDI-UTN.BA 1:10 ensayado en el INA (2017) y comportamiento ante súbita pérdida de carga eléctrica.
3. `Pelissero-2015-modelo-matematico-simulacion-electromecanica-undimotriz.pdf` — Pelissero et al. (*Proyecciones*, vol. 13, n.º 2, oct. 2015). Modelo matemático en Simulink de la cadena electromecánica boya–planetario–volante–generador y variación temporal de potencia eléctrica.
4. `Pelissero-2014-descripcion-dispositivo-undimotriz-parte-II.pdf` — Pelissero et al. (*Proyecciones*, vol. 12, n.º 1, **abr. 2014**, pese al nombre original del PDF que decía octubre). Detalle mecánico-cinemático del sistema multiplicador planetario, inversor de marcha unidireccional, volante de inercia y patente INPI (2013).
5. `CYTED-REMAR-2024-energias-del-mar-integracion-redes-Argentina.pdf` — Haim, Tula, Lifschitz y Cristofaro (CYTED Red REMAR, dic. 2024). Informe iberoamericano actualizado sobre recurso marino, integración en redes eléctricas (SADI) y estado de las investigaciones UTN en Argentina.

### Media relevancia (7 archivos)

- `Pelissero-2011-aprovechamiento-energia-undimotriz-UTN-FRBA.pdf` — Pelissero et al. (*Proyecciones*, vol. 9, n.º 2, oct. 2011). Artículo fundacional del grupo UTN FRBA sobre el recurso undimotriz y la propuesta inicial.
- `Garcia-2025-clima-olas-Necochea-Quequen-potencial-energetico.pdf` — García, Haim, Prario, Carreras y Tula (*Proyecciones*, vol. 23, n.º 1, abr. 2025). Medición de clima de olas en Necochea-Quequén y referencia al equipo UTN.BA (30–200 kW por boya).
- `Carreras-2021-potencial-undimotriz-Mar-del-Plata-SWAN.pdf` — Carreras, Haim, Tomazin y Pelissero (*Proyecciones*, año 19, vol. 1, abr. 2021). Modelado SWAN del potencial energético undimotriz en Mar del Plata.
- `Mosquera-2023-tesis-doctoral-control-avanzado-energia-undimotriz-UNLP.pdf` — Mosquera (Tesis Doctoral UNLP, ago. 2023). Control avanzado para maximización de extracción de potencia en convertidores de energía undimotriz (WECs) considerando límites físicos e integración a red.
- `Virla-2026-tesis-doctoral-sistemas-multipendulares-energia-undimotriz-UTN-FRBB.pdf` — Virla (Tesis Doctoral UTN FRBB, feb. 2026). Sistemas multipendulares para recolección de energía undimotriz y acciones electromagnéticas de control sobre el generador acoplado.
- `Baiocchi-2018-central-electrica-undimotriz-TFG-UTN.pdf` — Baiocchi (TFG Ingeniería Mecánica UTN, 2018). Diseño mecánico de central eléctrica undimotriz con sección general de selección de generador.
- `Barba-2026-generacion-electrica-olas-del-mar-TFG-UTN-FRT.pdf` — Barba y Salazar (TFG Ingeniería Mecánica UTN FRT, 2026). Diseño mecánico de captación undimotriz con breve capítulo sobre generadores trifásicos.

### Baja relevancia para medición eléctrica (7 archivos, conservados por solicitud)

- `Valdez-2015-simulacion-CFD-energia-undimotriz-OWC.pdf` — Valdez (*Proyecciones*, vol. 13, n.º 1, abr. 2015). Simulación CFD de columna de agua oscilante (OWC) y turbina Wells.
- `Jauregui-2017-efectos-ambientales-undimotriz-puerto-Quequen.pdf` — Jauregui, Haim, Lifschitz y Pelissero (*Proyecciones*, vol. 15, n.º 1, abr. 2017). Evaluación de impacto ambiental en Puerto Quequén.
- `Jauregui-2015-tesis-maestria-impacto-ambiental-undimotriz-Quequen.pdf` — Jauregui (Tesis de Maestría UTN FRBA, 2015). Estudio ambiental completo en escollera sur de Puerto Quequén (base del artículo de 2017).
- `DeCristofaro-2018-tecnologia-marina-energia-renovable-UTN-FRCH-ENABIO.pdf` — De Cristofaro et al. (1.º Foro IT-AR ENABIO, mar. 2018). Presentación institucional de líneas de I+D del grupo GEMyS (UTN FRCH).
- `Lifschitz-2023-tesis-doctoral-turbinas-hidrocineticas-UTN-FRCH.pdf` — Lifschitz (Tesis Doctoral UTN FRCH, 2023). Desarrollo fluidodinámico y estructural de turbinas hidrocinéticas (corrientes marinas/fluviales, no olas).
- `PireCortes-2018-aprovechamiento-energia-undimotriz-costa-asturiana-TFM.pdf` — Pire Cortés (TFM Univ. de Oviedo / Escuela Superior de la Marina Civil de Gijón, jul. 2018). Revisión descriptiva de tecnologías europeas e integración en la costa asturiana.
- `Haim-2013-plantas-solares-termoelectricas-torre-Argentina.pdf` — Haim (*Proyecciones*, vol. 11, n.º 2, oct. 2013). **Nota:** trata sobre **plantas solares termoeléctricas de torre** en Argentina (no sobre energía undimotriz), aunque pertenece al mismo autor del equipo UTN FRBA.

## Criterio de uso

Los PDFs locales sirven para lectura y trazabilidad del trabajo. La referencia
bibliográfica final debe verificarse contra la portada, versión y DOI de cada
documento. Las normas, datasheets y notas de aplicación no deben presentarse
como resultados experimentales del proyecto.
