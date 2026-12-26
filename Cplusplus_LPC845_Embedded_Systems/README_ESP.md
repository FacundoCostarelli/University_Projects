# Sistemas embebidos en C++ con el NXP LPC845

**Descripción Breve:** Siete proyectos bare-metal en C++ para el microcontrolador NXP LPC845 (ARM Cortex-M0+), desarrollados para la materia *Informática II* (Ingeniería Electrónica, UTN BA, 2024). Abarcan timers, interrupciones externas, PWM por software, antirrebote de teclas, displays de 7 segmentos multiplexados, teclados matriciales, comunicación UART y máquinas de estados finitos, con drivers orientados a objetos y sin sistema operativo.

---

## Tabla de Contenidos
1. [Proyectos](#proyectos)
2. [Arquitectura](#arquitectura)
3. [Instalación](#instalación)
4. [Uso](#uso)
5. [Detalle de los Proyectos](#detalle-de-los-proyectos)
6. [Problemas Comunes](#problemas-comunes)
7. [Fuentes De Consulta](#fuentes-de-consulta)
8. [Contribución](#contribución)
9. [Licencia](#licencia)
10. [Autores](#autores)
11. [Reconocimientos](#reconocimientos)

---

## Proyectos

| Proyecto | Temas |
| :--- | :--- |
| [1_Timers_External_Interrupts_&_PWM](1_Timers_External_Interrupts_&_PWM) | Timers por software, interrupciones de pin, ciclo de trabajo variable, cronómetro |
| [2_AT_Commands_State_Machine](2_AT_Commands_State_Machine) | Intercambio AT por UART, máquina de estados con timeout |
| [3_Debounce_7Segment_Display_&_Keypad](3_Debounce_7Segment_Display_&_Keypad) | Antirrebote, multiplexado de display, teclado matricial |
| [4_UART_Framed_Protocol](4_UART_Framed_Protocol) | Transmisión por polling y por interrupción, decodificación de la trama `#x$` |
| [5_Display_Keypad_&_UART_Exercise_Guide](5_Display_Keypad_&_UART_Exercise_Guide) | Nueve ejercicios que combinan teclado, display y puerto serie |
| [6_Serial_Frame_To_7Segment_Display_Practice_Exam](6_Serial_Frame_To_7Segment_Display_Practice_Exam) | Recepción serie con trama, mostrada en un display de 3 dígitos |
| [7_Alarm_State_Machine_Exam](7_Alarm_State_Machine_Exam) | Alarma con patrones de buzzer, del diagrama de estados UML al código |

---

## Arquitectura

- `Drivers/`: clases a nivel de registros para GPIO, interrupciones de pin, SysTick, timers, UART con buffers circulares, teclados y displays.
- `Aplicacion/` o `src/`: la aplicación de cada ejercicio y sus máquinas de estados.

`PerifericoTemporizado` es la clase base de todo objeto que depende del tiempo. La interrupción de SysTick ocurre cada 1 ms y llama al método `callback()` de cada objeto registrado, de modo que timers, antirrebote y refresco del display comparten una única base de tiempo. Los callbacks de la aplicación solo levantan flags; el trabajo lo hacen el lazo principal y las máquinas de estados.

```mermaid
flowchart LR
    ST["SysTick (1 ms)"] --> PT["PerifericoTemporizado<br/>callback()"]
    PT --> TI[Timer]
    PT --> DI["Digital_Input<br/>antirrebote"]
    PT --> TE[Teclado / TecladoLineal]
    PT --> D7[Display7Segs]
    TI --> FL[Flags]
    DI --> FSM
    TE --> FSM
    FL --> FSM["Lazo principal y<br/>máquinas de estados"]
    UA["UART con buffers circulares"] <--> FSM
    FSM --> D7
    FSM --> OUT["LEDs y buzzer"]
```
*Flujo de datos entre los drivers y la aplicación.*

---

## Instalación

**Requisitos Previos:**
- [MCUXpresso IDE](https://www.nxp.com/design/software/development-software/mcuxpresso-integrated-development-environment-ide:MCUXpresso-IDE), v11.10.0 o superior.
- Placa LPC845 Breakout Board (LPC845-BRK).
- Según el ejercicio: pulsadores, displays de 7 segmentos, teclado matricial, buzzer y adaptador USB-serie.

**Pasos:**
1. Clonar el repositorio:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/Cplusplus_LPC845_Embedded_Systems"
```

2. En MCUXpresso IDE elegir *Import project(s) from file system* y seleccionar la carpeta de un proyecto (o el `.zip` generado a partir de ella).
3. Compilar y grabar con *Debug*.

---

## Uso
Cada proyecto tiene un único `main` activo. El resto de los ejercicios está comentado en sus propios archivos, para poder conservarlos en el mismo proyecto. Para ejecutar otro ejercicio, comentar el archivo activo y descomentar el deseado.

---

## Detalle de los Proyectos

### 1. Timers, interrupciones externas y PWM
- `main1` y `main2`: LED que titila y reduce su período a la mitad, de 4 s a 500 ms, cada 10 s o con un pulsador.
- `main3` y `main3bis`: cambio de color del LED con una pulsación corta y encendido/apagado del sistema con una de 5 s.
- `main4` y `main4bis`: señal cuadrada de 1 s cuyo ciclo de trabajo sube 10 % con cada pulsación.
- `main5` (activo): agrega un cronómetro que mide el tiempo en alto de la señal.

### 2. Máquina de estados con comandos AT
Un pulsador envía `AT` por la UART. Si llega `OK` antes de 5 s se enciende el LED verde; si no, el rojo.

```mermaid
stateDiagram-v2
    [*] --> ENVIAR
    ENVIAR --> RECIBIR: pulsador / envía AT, inicia timer de 5 s
    RECIBIR --> ENVIAR: llega OK / LED verde
    RECIBIR --> ENVIAR: vence el timer / LED rojo
```

### 3. Antirrebote, display de 7 segmentos y teclado
- `TPL4_1` a `TPL4_4`: contador con tecla sin rebote, display multiplexado de 3 dígitos, ajuste de la frecuencia de refresco y apagado tras 10 s sin actividad.
- `TPL4_5` (activo): el contador se maneja desde el teclado matricial.

![Multiplexado del display](Images/Display_Multiplexing_Timing.png)
*Multiplexado del número 247 con cambio de dígito cada 4 ms. RST vuelve al primer dígito y cada pulso de CLK pasa al siguiente.*

![Antirrebote de una tecla](Images/Debounce_Timing.png)
*Antirrebote: la salida cambia solo cuando la entrada se mantiene estable durante 5 lecturas seguidas, una por ms.*

> Las señales de esta sección y de la 7 se obtuvieron ejecutando en una PC el código de los proyectos con pines simulados. No son mediciones en la placa.

### 4. Protocolo UART con trama
- `main1` y `main2`: un pulsador envía `1`, `2` o `3`, y el carácter recibido selecciona el color del LED.
- `main3` (activo): el mismo dato viaja dentro de una trama `#x$`, enviada por interrupción y validada con una máquina de estados.

### 5. Guía de ejercicios de display, teclado y UART
- `main1` a `main3`: transmisión periódica, respuesta a Enter, y eco de dígitos con conversión de minúsculas a mayúsculas.
- `main4` y `main5`: aviso de teclas presionadas y soltadas (interrupción externa y teclado lineal).
- `main6`: configuración inicial del teclado 4x3, sin lógica de aplicación.
- `main7`: código ingresado por teclado, mostrado en el display y enviado por puerto serie.
- `main8_y_9` (activo): código ingresado en una fila del display y código recibido en la otra, con tramas `#ddd$`.

### 6. Trama serie a display de 7 segmentos (práctica de parcial)
Recibe tres dígitos entre `0xEE` y `0xAA`, los convierte en un número y al presionar el pulsador lo muestra en un display de 3 dígitos con apagado automático a los 5 s.

### 7. Máquina de estados de una alarma (examen)
Un pulsador inicia y detiene la alarma. Mientras está activa, alterna 10 s de buzzer intermitente (500 ms encendido, 1 s apagado) con 5 s de sonido continuo.

![Diagrama de estados de la alarma](7_Alarm_State_Machine_Exam/Alarm_State_Machine_Diagram.jpeg)
*Diagrama de estados del examen.*

![Señal del buzzer](Images/Alarm_Buzzer_Timing.png)
*Señal del buzzer durante dos vueltas, simulada en una PC. La segunda pulsación detiene la alarma.*

> El examen se resolvió sin los drivers completos. Para que compile, esta versión agrega los archivos de drivers faltantes, la llamada a `InicializarHW()` y los prototipos de los callbacks, corrige dos constantes mal escritas, y reemplaza `SetPin()`, `ClrPin()` y `PinInt::falling_edge` por sus equivalentes en estos drivers. La lógica de la máquina de estados se mantuvo, salvo una corrección: el timer de 5 s ahora se detiene al terminar el tono continuo. Antes, ese tono solo se escuchaba en la primera vuelta.

---

## Problemas Comunes
1. **Estado de compilación:** todos los archivos fuente se compilaron con Arm GNU Toolchain 16.2 para Cortex-M0+, con un solo `main` por proyecto. Esta versión no se volvió a compilar en MCUXpresso ni a probar en la placa.
2. **Orden de los dígitos en el proyecto 6:** el primer dígito recibido es la unidad, por lo que la trama `1 2 3` se muestra como 321. En el proyecto 5 el primero es la centena.
3. **Pulsador justo a los 10 s en el proyecto 7:** si la pulsación se detecta en la misma pasada del lazo principal en que vencen los 10 s, no se cumple ninguna de las dos condiciones de la máquina de estados y la alarma queda encendida hasta un reset. Es muy poco probable.
4. **Dos definiciones de `main`:** hay más de un ejercicio descomentado.

---

## Fuentes De Consulta
- NXP, *LPC84x User Manual* (UM11029).
- NXP, *LPC845 Breakout Board User Manual*.
- [Oxímetro de pulso](../Cplusplus_Pulse_Oximeter/README_ESP.md), proyecto final de la misma materia.

---

## Contribución
Toda colaboración es bienvenida: realizá un fork del repositorio, creá una rama, hacé commit de los cambios y abrí un pull request que los describa.

---

## Licencia
Este proyecto está licenciado bajo la Licencia Pública General GNU v3.0. Ver el archivo [LICENSE](../LICENSE).

Los drivers base (archivos con `Author: chor`) pertenecen a la cátedra de Informática II. Los archivos de arranque y `LPC845.h` pertenecen a NXP Semiconductors y conservan sus propios términos de licencia.

---

## Autores
- Facundo Costarelli

---

## Reconocimientos
- Cátedra de Informática II, UTN BA, por los drivers base y las guías de ejercicios.

**Abreviaturas:** FSM: máquina de estados finitos. GPIO: entrada/salida de propósito general. PWM: modulación por ancho de pulso. UART: transmisor-receptor asíncrono universal. UTN BA: Universidad Tecnológica Nacional, Facultad Regional Buenos Aires.
