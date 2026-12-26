# Evidencia de fabricación R01

Esta carpeta separa el paquete realmente enviado o recibido de fabricación
respecto de los archivos fuente del diseño KiCad.

## Dónde pegar los archivos

Colocar los archivos Gerber, drills y, si están disponibles, el ZIP original
del fabricante en:

`received-gerbers/`

No modificar ni renombrar el ZIP original. Si se agrega una copia descomprimida
para inspección, conservar también el archivo original.

## Paquete recibido el 28/09/2026

El paquete actualmente contiene 14 archivos:

- cobre superior e inferior;
- máscara y pasta de soldadura superior e inferior;
- serigrafía superior e inferior;
- contorno `Edge_Cuts`;
- archivo de trabajo KiCad `.gbrjob`;
- taladros PTH y NPTH;
- mapas de taladros PTH y NPTH.

El manifiesto declara:

- KiCad Pcbnew 10.0.3;
- proyecto `IL300_Isolated_AFE`;
- revisión `R01`;
- identificador de proyecto coincidente con el proyecto KiCad local;
- dimensiones declaradas de 115.05 mm por 75.05 mm;
- placa de dos capas y espesor declarado de 1.6 mm.

Los encabezados Gerber también contienen el identificador de proyecto y la
fecha de generación del 05/09/2026. Esta coincidencia establece que el paquete
fue exportado desde una configuración documental compatible con R01. No
demuestra por sí sola que sea el ZIP finalmente enviado a JLCPCB ni que la
placa haya sido fabricada o montada.

Los hashes SHA-256 se registran en
[`received-gerbers-sha256.txt`](received-gerbers-sha256.txt). Si se recibe el
ZIP original, debe agregarse sin reemplazar estos archivos.

## Archivos esperados

- capas de cobre (`F_Cu`, `B_Cu` y capas internas si existen);
- máscaras y serigrafías;
- `Edge_Cuts`;
- archivos de taladros PTH y NPTH;
- archivo de contorno o documentación del fabricante;
- ZIP original recibido de JLCPCB, si está disponible.

## Verificación posterior

Después de copiar el paquete se comprobará:

1. nombre de la placa y revisión;
2. fecha o identificador del paquete;
3. presencia de todas las capas y drills;
4. correspondencia con `IL300_Isolated_AFE_R01.kicad_pcb`;
5. diferencias geométricas, de taladros, contorno y capas;
6. coherencia con la BOM y el montaje real.

La presencia de un ZIP o la coincidencia de nombres no demuestra por sí sola
que el paquete corresponda al hardware fabricado. La conciliación se
documentará con hashes, listado de archivos y observaciones.
