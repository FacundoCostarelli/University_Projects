# Visor ADC por UART

[English](README_ENG.md) | **Español**

Aplicación de escritorio para recibir bloques de muestras ADC desde un
microcontrolador y graficarlos en tiempo real. La interfaz usa PyQt6 y
pyqtgraph; la comunicación usa pyserial.

## Estado actual

- Recibe ventanas multicanal temporalmente coherentes.
- Interpreta muestras `uint16_t` intercaladas por instante.
- Valida COBS, CRC-16/CCITT-FALSE, versión, tipo y longitud de cada trama.
- Descarta una trama inválida y continúa desde el siguiente delimitador.
- Mantiene un buffer independiente para cada canal recibido.
- Grafica tensión y corriente con escalas configurables en V y A.
- Muestra tensión y corriente RMS, niveles DC, frecuencia, potencia activa y
  aparente, factor de potencia y THD mediante `MSG_POWER_MEASUREMENTS` (`0x06`).
  Mantiene compatibilidad con las mediciones de tensión legadas `0x02`.
- Incluye un monitor de los caracteres ASCII imprimibles recibidos por UART.
- El monitor identifica las tramas binarias válidas como `MSG_SAMPLES (0x01)`,
  `MSG_MEASUREMENTS (0x02)` o `MSG_POWER_MEASUREMENTS (0x06)` y muestra
  secuencia, timestamp y campos de diagnóstico relevantes.
  Los bytes binarios no imprimibles se omiten de esta vista.
- Interpreta los indicadores de validez del firmware y nunca presenta una THD
  inválida transmitida como cero como si fuese una medición de 0 %.
- Muestra Q1 (reactiva fundamental, con signo), D (distorsión) y N (no
  activa) según IEEE 1459 cuando recibe `MSG_POWER_MEASUREMENTS` versión 2.
  Marca el signo de Q1 como provisorio mientras la fase no esté calibrada
  y oculta Q1/D si el firmware indica fundamental no determinable. Hasta el
  29/09/2026 la reactiva quedaba pendiente porque el protocolo no la
  transmitía (supersedido).
- Muestra en el encabezado la frecuencia de muestreo informada por cada trama
  `MSG_SAMPLES`, separada de la frecuencia eléctrica medida.
- Permite configurar puerto, baud rate, historial y escala vertical.
- Incluye un simulador de tres canales y pruebas unitarias del protocolo.
- Usa una máquina de estados explícita (`DISCONNECTED`, `CONNECTING`,
  `CONNECTED`, `ACQUIRING`, `PAUSED`, `STALE` y `ERROR`). Conserva la última
  captura y la marca como congelada ante timeout o desconexión.
- Detecta CRC inválido, saltos y rollover de secuencia, clipping con margen,
  timeout y frecuencia fuera del rango operativo configurable.
- Incluye perfiles y preferencias persistentes mediante `QSettings`.
- Rechaza mediciones no finitas, magnitudes negativas inválidas y muestras que
  exceden la resolución ADC declarada.
- Correlaciona los mensajes de muestras y mediciones mediante `timestamp_us`
  antes de actualizar las tarjetas.
- Utiliza buffers circulares NumPy y extrae únicamente la región necesaria para
  el oscilograma.

El visor implementa actualmente `MSG_SAMPLES`, `MSG_MEASUREMENTS` y
`MSG_POWER_MEASUREMENTS`. Los mensajes de estado, configuración y error
continúan reservados.

## Arquitectura

```text
Microcontrolador                         Aplicación PyQt

Timer → ADC → DMA → bloque        UART → hilo lector → StreamDecoder
                    ↓                                     ↓
              CRC16 + COBS                         bloques validados
                    ↓                                     ↓
                 UART DMA                         buffers por canal
                                                          ↓
                                                    gráfica periódica
```

La lectura serie se ejecuta fuera del hilo gráfico. La interfaz se actualiza
cada 40 ms y no por cada muestra recibida.

## Instalación

```bash
cd software/uart_adc_viewer
python3 -m venv .venv
source .venv/bin/activate       # Windows: .venv\Scripts\activate
python -m pip install -r requirements.txt
```

## Ejecutables de release

Las releases etiquetadas como `v*` generan automáticamente ejecutables
autocontenidos para Windows y Linux mediante PyInstaller junto con `LICENSE`,
`THIRD_PARTY_NOTICES.md` y `SHA256SUMS`; verificar el hash antes de ejecutar un
binario descargado.

Para generar un ejecutable localmente (en Windows usar `;` en lugar de `:` en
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

El ejecutable se crea en `dist/`. PyInstaller no firma el binario; en Windows
SmartScreen puede mostrar una advertencia hasta que el archivo sea distribuido
con una firma de código confiable.

## Prueba sin microcontrolador

Terminal 1 (Linux/macOS):

```bash
python -m tools.simulator
```

El simulador imprime el nombre del puerto virtual, por ejemplo
`/dev/pts/7`, y transmite tres canales senoidales. En otra terminal:

```bash
python app.py
```

Elegir el puerto indicado, `921600` baud y presionar **Conectar**.

En Windows se pueden usar dos puertos virtuales enlazados (por ejemplo,
com0com) y pasar el puerto transmisor al simulador:

```powershell
python -m tools.simulator --port COM10
```

## Uso con el microcontrolador

1. Configurar UART como 8N1, sin control de flujo, inicialmente a 921600 baud.
2. Implementar las tramas de [PROTOCOL.md](PROTOCOL.md).
3. Enviar bloques multicanal de 32 a 256 muestras por canal. Se recomiendan 128.
4. Conectar el puerto, elegir el historial visible y presionar **Conectar**.

La implementación recomendada del lado del micro está documentada en
[MICROCONTROLLER_INTEGRATION.md](MICROCONTROLLER_INTEGRATION.md).

## Controles de la interfaz

| Control | Función | Valor inicial |
|---|---|---:|
| `Puerto` | Puerto serie detectado por el sistema | — |
| `Baud` | Velocidad UART | 921600 |
| `Ventana` | Intervalo temporal visible, ajustable entre 0,0002 y 0,10 s | 0,1 s |
| `Y mín` | Límite inferior de la gráfica | 0 |
| `Y máx` | Límite superior de la gráfica | 4095 |
| `Actualizar puertos` | Vuelve a enumerar puertos serie | — |
| `Pausar` | Congela la gráfica sin detener la recepción UART | — |
| `Ocultar UART` | Oculta o vuelve a mostrar el monitor ASCII | — |
| `Limpiar UART` | Borra el historial del monitor ASCII | — |
| `Conectar` | Abre o cierra la conexión | — |
| `Configuración` | Abre preferencias, alarmas, registro y perfiles | — |

El oscilograma ofrece dos modos desde **Configuración → Adquisición**:

- `Fija (trigger)`: valor predeterminado. Busca un flanco ascendente en tensión
  y aplica la misma ventana a tensión y corriente, manteniendo su relación de
  fase.
- `Tiempo real`: desplaza continuamente la ventana con las últimas muestras.

En ambos modos el eje temporal se construye con el `timestamp_us` de cada
bloque (extendido más allá del desborde de 32 bits), no con el índice de
muestra. La curva se corta cuando el bloque no empieza donde terminó el
anterior (tolerancia de media muestra), cuando hay salto de `sequence` o
cuando cambia la tasa de muestreo, de modo que una pérdida o un reinicio no se
muestran como forma de onda continua (hallazgo F02, auditoría 2026-09-28).

## Configuración persistente

La organización de `QSettings` es `UTN R4053 Grupo 5` y la aplicación es
`Power Meter UART ADC Viewer`. El sistema operativo decide la ubicación
apropiada (Registro de Windows o archivo de preferencias del usuario); nunca se
escribe configuración dentro del repositorio. El esquema vigente es la versión
3. El arranque combina valores predeterminados con valores persistidos,
conserva los válidos, reemplaza solamente tipos o rangos inválidos y registra
las correcciones en el monitor técnico.

El diálogo separa Comunicación, Adquisición, Visualización, Magnitudes,
Alarmas, Registro y Avanzado. Escalas, decimales, colores, ventana, visibilidad
y alarmas se aplican en ejecución. Baud rate y timeout de lectura se marcan
como pendientes hasta una reconexión controlada. Los perfiles integrados
`Laboratorio` y `Simulación` no se pueden eliminar; los personalizados se
pueden crear, duplicar, renombrar, eliminar, importar y exportar como JSON.

Las opciones de guardado/exportación de ensayos, pausa completa y limpieza
opcional del parser permanecen ocultas mientras no exista un backend que les dé
un efecto verificable. Las opciones visibles de conservación de captura,
umbrales, timeout, sonido, frecuencia de tarjetas y reconexión están
conectadas al comportamiento de la aplicación.

Unidades: el protocolo transporta siempre V y A. Las tarjetas admiten `V`/`mV`
y `A`/`mA` y aplican el factor de conversión (1,5 V se presenta como
`1500 mV`); otros valores se rechazan al validar la configuración. El
oscilograma grafica en V y A y pyqtgraph ajusta el prefijo SI del eje. No
existe todavía exportación de ensayos, por lo que no hay conversión que aplicar
allí (hallazgo F03, auditoría 2026-09-28).

Desde el [issue #13](https://github.com/ebelmonteutn/power-meter/issues/13) la
unidad de las tarjetas no se elige en el diálogo de configuración: alcanza con
el prefijo automático de los ejes. Se cambia en el perfil
(`magnitudes/voltage_unit` y `magnitudes/current_unit`). La prueba
`test_cards_and_axes_agree_on_units` verifica que tarjetas y ejes no se
contradicen: cuando el eje pasa a mV o a mA usa el mismo factor que la tarjeta,
y el rótulo del eje en el lugar del valor medido da el mismo número. La
exportación quedó en el
[issue #38](https://github.com/ebelmonteutn/power-meter/issues/38). (Los
issues están en el repositorio privado del grupo: solo los abre el equipo.)

Los JSON exportados contienen versión de esquema, fecha, versión de aplicación,
perfil y preferencias validadas. Campos desconocidos se ignoran y el archivo
no contiene código ejecutable. La calibración metrológica usa el grupo
independiente `calibration/`: restaurar preferencias no borra ganancia, offset
ni futuros metadatos de calibración. No se persisten estados de error, muestras,
capturas congeladas, secuencias ni contadores temporales.

El eje izquierdo representa tensión en V y el derecho corriente en A. La
conversión lineal `cuenta × ganancia + offset` se configura por canal en la
pestaña Visualización. Los controles `V mín` y `V máx` modifican el eje de
tensión; el eje de corriente utiliza autoescala independiente.

Para observar señales de hasta 20 kHz, la ventana puede reducirse a 0,2 ms. El
microcontrolador debe adquirir por encima de 40 kS/s para evitar aliasing; se
recomiendan al menos 200 kS/s para disponer de unas 10 muestras por ciclo a
20 kHz. El visor no puede recuperar información que no haya sido muestreada por
el ADC.

Las muestras crudas todavía no se convierten a volts. Los valores RMS ya llegan
calculados por el firmware y se muestran directamente en volts.

## Estructura del proyecto

```text
uart_adc_viewer/
├── app.py                         Punto de entrada
├── adc_viewer/
│   ├── main_window.py             Interfaz, buffers y gráfica
│   ├── protocol.py                COBS, CRC y formatos 0x01/0x02/0x06
│   └── serial_worker.py           Lectura UART en hilo separado
├── tools/
│   └── simulator.py               Fuente de tres señales virtuales
├── tests/
│   └── test_protocol.py           Pruebas del codec y recuperación
├── PROTOCOL.md                    Especificación binaria normativa
└── MICROCONTROLLER_INTEGRATION.md Guía para implementar el transmisor
```

## Validación

Las pruebas no necesitan dependencias externas:

```bash
python -m unittest discover -s tests -v
```

Las pruebas cubren el vector conocido del CRC, ida y vuelta COBS, serialización
multicanal, recepción fragmentada, el vector de referencia de `0x06`, mensajes
intercalados, recuperación después de corrupción y rechazo de longitudes o
dimensiones incoherentes.

## Capturas de verificación

Las capturas generadas sin hardware se guardan en [`screenshots/`](screenshots/)
y cubren desconectado, conectando, adquiriendo, pausa, datos congelados,
desconexión del dispositivo, frecuencia fuera de rango y pérdida de paquetes.

## Limitaciones conocidas

- No se guardan muestras en archivos.
- No se implementan todavía `MSG_STATUS`, `MSG_CONFIG` ni `MSG_ERROR`.
- El orden lógico intercalado no corrige el desfase físico entre canales de un
  ADC multiplexado.
- El simulador genera tres canales para demostrar la interfaz; la integración
  inicial recomendada del instrumento utiliza dos, tensión y corriente.
- Con tramas `MSG_POWER_MEASUREMENTS` versión 1, Q1, N y D se muestran sin
  valor. La interfaz no las infiere a partir de P y S.
- Q1, N y D se verificaron sólo con señales sintéticas. El signo de Q1 es
  provisorio hasta calibrar la fase entre canales.

## Licencia y avisos de terceros

El visor de escritorio (`software/uart_adc_viewer/`) se licencia bajo **GNU
GPL-3.0** ([`LICENSE`](LICENSE)) debido a su integración con `PyQt6`, y las
dependencias externas se detallan en
[`../../THIRD_PARTY_NOTICES.md`](../../THIRD_PARTY_NOTICES.md). El resto del
repositorio (firmware, hardware y documentación) conserva la licencia indicada
en [`../../LICENSE`](../../LICENSE). Ambos textos pueden consultarse también desde
el botón **Licencia y avisos** de la ventana principal.

- **Contacto:** `ebelmonte@frba.utn.edu.ar` — Departamento de Ingeniería
  Electrónica, Universidad Tecnológica Nacional (UTN FRBA), Ciudad Autónoma de
  Buenos Aires, Argentina.
