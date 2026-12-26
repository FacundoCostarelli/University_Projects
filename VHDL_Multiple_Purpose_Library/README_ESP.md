# Biblioteca VHDL de propósito múltiple

**Descripción Breve:** Colección de módulos VHDL reutilizables, desde compuertas lógicas hasta una UART y una ALU, la mayoría con su testbench. Provienen de los [mini proyectos en VHDL](../VHDL_Mini_Projects/README_ESP.md) y varios se usan en el [procesador de 16 bits](../VHDL_ProcessorDesign_Project/README_ESP.md).

---

## Tabla de Contenidos
1. [Módulos](#módulos)
2. [Simulaciones](#simulaciones)
3. [Estructura de Carpetas](#estructura-de-carpetas)
4. [Instalación y Uso](#instalación-y-uso)
5. [Problemas Comunes](#problemas-comunes)
6. [Fuentes De Consulta](#fuentes-de-consulta)
7. [Contribución](#contribución)
8. [Licencia](#licencia)
9. [Autores](#autores)
10. [Reconocimientos](#reconocimientos)

---

## Módulos

### Lógica combinacional

| Módulo | Contenido |
| :--- | :--- |
| [Logic_Gates](Logic_Gates) | Compuertas AND de 4 y N entradas, compuertas en cascada, sumador completo |
| [Coders](Coders) | Codificadores 8 a 3, con y sin señales de habilitación |
| [Decoders](Decoders) | Decodificadores 3 a 8 y decodificador de 7 segmentos |
| [Multiplexers](Multiplexers) | Multiplexor de 4 entradas |
| [Converters](Converters) | Binario a Gray y Gray a binario |
| [Parity](Parity) | Generadores de paridad |
| [Comparators](Comparators) | Comparadores con signo, sin signo y de caracteres |

### Aritmética

| Módulo | Contenido |
| :--- | :--- |
| [Adders](Adders) | Sumadores de N bits con y sin signo, con acarreo |
| [Subtractors](Subtractors) | Restadores de N bits con préstamo |
| [Adders_Substractors](Adders_Substractors) | Sumador/restador combinado con overflow |
| [Dividers](Dividers) | Divisores de 8 bits |
| [Overflow](Overflow) | Cálculo de overflow |
| [Saturators](Saturators) | Saturador de 16 a 8 bits |
| [Compading](Compading) | Compresión ley A |
| [Decompanding](Decompanding) | Expansión ley A |
| [Rotator](Rotator) | Rotador combinacional |
| [MiniAlu](MiniAlu) | ALU reducida |
| [Alu](Alu) | ALU de 16 bits con acumulador, flags y saturación |

### Lógica secuencial

| Módulo | Contenido |
| :--- | :--- |
| [Latch](Latch) | Latches D |
| [Flip_Flops](Flip_Flops) | Flip-flops D y T con variantes de reset, set y enable |
| [ShiftRegisters](ShiftRegisters) | Registros de desplazamiento con enable, dirección y carga paralela |
| [Counters](Counters) | Contadores binarios, bidireccionales, de módulo, en anillo, Johnson, de Fibonacci y de flancos |
| [Lfsr](Lfsr) | LFSR de Fibonacci y de Galois |
| [Detectors](Detectors) | Detector de flancos |
| [SckEdgeDetector](SckEdgeDetector) | Detectores de flancos y niveles para relojes serie |
| [Sequencers](Sequencers) | Generadores y detectores de secuencias |
| [Fsm](Fsm) | Ejemplos Mealy y Moore |
| [Blinking_1Sec](Blinking_1Sec) | Parpadeo de 1 s |
| [StopWatch](StopWatch) | Cronómetro |

### Memoria, comunicación y top level

| Módulo | Contenido |
| :--- | :--- |
| [BlockRamTest0](BlockRamTest0) | Prueba del IP core de Block RAM |
| [ProgramCounter](ProgramCounter) | Contador de programa con memoria de instrucciones |
| [Uart](Uart) | Transmisor, receptor y top level de UART |
| [Top](Top) | Envoltorio para probar en placa un LFSR de 1024 bits |

---

## Simulaciones
Formas de onda obtenidas al ejecutar los testbenches de la biblioteca en el simulador de Vivado 2024.2 (xsim).

### ALU de 16 bits

El acumulador `acc` se actualiza en cada flanco de reloj con `ena` activo: carga `5555`, AND con `AAAA` (resultado 0, se activa `zero`), OR y XOR con `BBBB`, y la suma 3 + 2 = 5. Luego `7FFE` + 2 produce overflow (`8000`). Con la saturación activada, la misma suma se limita a `7FFF`.

![Simulación de la ALU](Images/ALU_Simulation.png)

### UART

El transmisor envía cuatro bytes: `AA`, `00`, `FF` y `55`. Cada trama tiene un bit de inicio, ocho de datos (primero el menos significativo) y uno de parada.

![Simulación del transmisor UART](Images/UART_Transmitter_Simulation.png)

El receptor recupera el byte de la línea `rx` y avisa con un pulso en `dataRd`:

![Simulación del receptor UART](Images/UART_Receiver_Simulation.png)

```mermaid
stateDiagram-v2
    [*] --> stIdle
    stIdle --> stReceiveBits: flanco descendente en rx (bit de inicio)
    stReceiveBits --> stEofRx: todos los bits recibidos
    stEofRx --> stIdle: activa dataRd
```
*Máquina de estados del receptor.*

### LFSR de Fibonacci

Con 4 bits recorre los 15 valores distintos de cero antes de repetir la secuencia:

![Simulación del LFSR](Images/LFSR_Fibonacci_Simulation.png)

### Contador Johnson

Realimenta el bit de salida invertido, por lo que solo cambia un bit en cada paso:

![Simulación del contador Johnson](Images/Johnson_Counter_Simulation.png)

---

## Estructura de Carpetas
```text
Modulo/
├── src/  # Fuentes sintetizables (.vhd) y restricciones (.xdc)
└── sim/  # Testbenches (_tb.vhd)
```
`BlockRamTest0`, `Lfsr` y `Uart` tienen pequeñas variantes de esta estructura.

---

## Instalación y Uso
**Requisitos Previos:** AMD Vivado 2024.2 o superior. Los módulos VHDL puros también sirven con otras herramientas; los que tienen archivos `.xci` necesitan Vivado.

1. Clonar el repositorio:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/VHDL_Multiple_Purpose_Library"
```

2. En el proyecto de Vivado elegir *Add Sources* y agregar los archivos de la carpeta `src` del módulo.
3. Para simularlo, agregar los archivos de `sim` como fuentes de simulación y definir el testbench como top.
4. Instanciar la entidad y ajustar sus generics, por ejemplo:

```vhdl
LFSR_inst : entity work.lfsr_F
    generic map (N => 8)
    port map (clk => clk, rst => rst, inits => semilla, taps => taps, salida => q);
```

---

## Problemas Comunes
1. **Entidad no encontrada:** algunos módulos usan otros. Agregar también esas fuentes (por ejemplo, la UART necesita contadores y registros de desplazamiento).
2. **Los pines no coinciden con la placa:** los archivos `.xdc` son para la Digilent Zybo.
3. **IP core bloqueado:** usar *Report IP Status* y *Upgrade IP* para actualizar los `.xci`.

---

## Fuentes De Consulta
- [Block Memory Generator (PG058)](BlockRamTest0/pg058-blk-mem-gen.pdf), AMD.
- Guía de clase de Técnicas Digitales I, Jerónimo F. Atencio, UTN BA.

---

## Contribución
Toda colaboración es bienvenida: realizá un fork del repositorio, creá una rama, hacé commit de los cambios y abrí un pull request que los describa.

---

## Licencia
Este proyecto está licenciado bajo la Licencia Pública General GNU v3.0. Ver el archivo [LICENSE](../LICENSE).

---

## Autores
- Facundo Costarelli

---

## Reconocimientos
- Profesor Jerónimo F. Atencio, Técnicas Digitales I, UTN BA.

**Abreviaturas:** ALU: unidad aritmético-lógica. FSM: máquina de estados finitos. LFSR: registro de desplazamiento con realimentación lineal. UTN BA: Universidad Tecnológica Nacional, Facultad Regional Buenos Aires.
