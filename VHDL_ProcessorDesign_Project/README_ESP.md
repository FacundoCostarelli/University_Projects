# Sistema Microprocesador de 16-bits con UART y I/O - Proyecto Integrado

![Estado del Proyecto](https://img.shields.io/badge/Estado-Completado-success) ![VHDL](https://img.shields.io/badge/Lenguaje-VHDL-blue) ![Vivado](https://img.shields.io/badge/IDE-Vivado-orange)

> **Diseño de Microprocesador** > **Institución:** Universidad Tecnológica Nacional (UTN BA)  
> **Ingeniero:** Facundo Costarelli

---

## Sobre el Proyecto

Este repositorio contiene el diseño e implementación completa de un **Sistema Microprocesador de 16 bits**. El objetivo principal fue diseñar una **Unidad de Control (UC)** robusta capaz de orquestar un Datapath completo que incluye una Unidad Aritmético-Lógica (ALU), Contador de Programa (PC), memorias RAM/ROM, periféricos de comunicación UART Tx-Rx y puertos IO.

El sistema fue diseñado utilizando **VHDL** y sintetizado/simulado en **AMD Vivado 2024.2**. El diseño cuenta con una Arquitectura de Set de Instrucciones (ISA) de 32 bits que procesa datos de 16 bits, capaz de realizar cálculos aritméticos, operaciones lógicas, gestión de memoria y comunicación serie vía RS-232 (UART).

**Especificaciones:** [Descargar Especificaciones Oficiales (Project_Guide.pdf)](./Documents_And_Reference_Sources/Project_Guide.pdf)

---

## Arquitectura del Sistema

El proyecto está estructurado jerárquicamente, con `microIO.vhd` actuando como la **Entidad Top Level**. Este módulo interconecta la Unidad de Control con el camino de datos y las interfaces de E/S.

```mermaid
flowchart LR
    PC["PC + pcMem (ROM)"] -- "pcData [31:0]" --> UC["UC (FSM) + ramMem (RAM)"]
    UC -- "pcEna, pcPl, pcPlAddr" --> PC
    UC -- "aluEna, aluCode, aluOp" --> ALU["ALU + rot"]
    ALU -- "aluAcc, flags Z/N/V/C" --> UC
    UC -- "portWrEna, portWrReg" --> IO["portIO"]
    IO -- "portRdReg" --> UC
    UC -- "uartDataWr, uartDataTx" --> UART["UART Tx/Rx"]
    UART -- "uartDataRx" --> UC
    IO <--> PINS["portRd / portWr"]
    UART <--> SER["uartRx / uartTx"]
```
*Diagrama en bloques obtenido de los port maps de `microIO.vhd`.*

### 1. Unidad de Control (UC) - El "Cerebro"
La **UC** es el módulo más complejo. Implementa una **Máquina de Estados Finitos (FSM)** que decodifica las instrucciones de 32 bits recibidas del PC.
* **¿Por qué?** Para coordinar los tiempos entre la búsqueda de una instrucción (Fetch), la decodificación del código de operación (Decode) y la ejecución (Execute), habilitando la ALU o la escritura en RAM/UART según corresponda.
* **Función:** Lee los bits `[22:21]` de la instrucción para determinar el tipo de operación (ALU, JMP, MOV) y controla las señales específicas (`aluEna`, `portWrEna`, `pcPl`, etc.).

### 2. Unidad Aritmético-Lógica (ALU)
Unidad de procesamiento de 16 bits diseñada para tareas de señales complejas.
* **Características Clave:**
    * **Lógica de Saturación:** Previene el desbordamiento aritmético (wrap-around). Si una suma excede el valor máximo de 16 bits, se fija en `0x7FFF` en lugar de pasar a negativo. Analogamente ocurre lo mismo con la resta, si esta excede, el valor mínimo de 16 bits, se fija en `0x8000`. 
    * **Lógica de Compuertas:** Realiza las operaciones `and`, `or`, `xor`. 
    * **Barrel Shifter:** Implementa lógica de rotación de bits mediante el módulo `rot.vhd`.
    * **Flags:** Actualiza banderas de estado (`Zero`, `Negative`, `Overflow`, `Carry`) que retroalimentan a la UC para los saltos condicionales.

### 3. Contador de Programa (PC)
Gestiona el flujo de instrucciones.
* **Secuencial vs. Salto:** Normalmente incrementa la dirección en 1. Sin embargo, cuando ocurre una instrucción `JMP`, la UC activa la señal de **Carga Paralela (PL)**, forzando al PC a saltar a una dirección específica definida en la instrucción.

### 4. UART (Transmisor-Receptor Asíncrono Universal)
Módulo de comunicación serie full-duplex que cumple con el estándar RS-232.
* **Módulo RX:** Implementa una técnica de muestreo en la **mitad del periodo de bit** (M/2) para asegurar la integridad de los datos e inmunidad al ruido.
* **Módulo TX:** Utiliza un registro de desplazamiento configurable para serializar los datos paralelos.

### 5. Puerto E/S (`portIO.vhd`)
Registros de datos de entrada y salida del microprocesador.
* Las entradas y salidas pasan a través de Flip-Flops tipo D quedando registrados los datos. **¿Por qué Registrado?** Esta sincronización es vital para prevenir problemas de **metaestabilidad** al interconectar el mundo externo asíncrono con el reloj interno síncrono del procesador.

---

## Set de Instrucciones (ISA)

El procesador utiliza un ancho de instrucción fijo de 32 bits para manipular datos de 16 bits. La decodificación es manejada por la UC basada en la siguiente estructura:

| Rango de Bits | Función | Descripción |
| :--- | :--- | :--- |
| **[22:21]** | **Tipo de Opcode** | `00`: NOP, `01`: Op ALU, `10`: Saltos (Flujo de Control), `11`: Memoria/IO MOV |
| **[20:17]** | **Sub-Opcode** | Especifica la operación exacta (ej. ADD, SUB, AND, JMP_Z, MOV_UART) |
| **[16]** | **Sel. Fuente** | Selecciona entre Valor Literal o contenido de RAM |
| **[15:0]** | **Operando** | Valor Literal o Dirección |

**Documentación:** [Descargar PDF del Set de Instrucciones](./Documents_And_Reference_Sources/microIO_2023InstructionSet.pdf)

---

## Simulación y Pruebas

El sistema fue validado utilizando un **Testbench** (`microIO_tb.vhd`). Se utilizaron tres archivos COE para cargar la ROM de Instrucciones:

1.  **`test00.coe`**: Prueba de sanidad inicial (toggling básico de puertos).
2.  **`test01.coe`**: Suite de validación completa incluyendo aritmética, saturación y saltos condicionales.
3.  **`test02.coe`**: Suite de validación específico para caso especial donde en la suma, uno de los operandos vale 1 literal.

### Cómo correr la simulación
Para obtener la vista de señales ya preparada, carga el archivo de configuración de ondas personalizado provisto en el repositorio:
* Archivo: `Code_Templates/waveform/microIO_tb_behaveFacundo.wcfg`

### Análisis del Caso de Prueba: `test01.coe`
Este programa valida la tabla de verdad `Instruction_test01.pdf`. Ejecuta:
1.  **Movimiento de Datos:** Carga de valores en el acumulador.
2.  **Aritmética:** Realización de sumas que disparan la saturación.
3.  **Saltos:** Prueba de Saltos Condicionales (`JMP Z`, `JMP N`) basados en los flags de la ALU.

**Verificación:** [Descargar Tabla de Verdad Test01 (PDF)](./Documents_And_Reference_Sources/Instruction_test01.pdf)

---

## Estructura del Proyecto y Submódulos

```text
Code_Templates/
├── src/microIO/
│   ├── microIO.vhd                                     # Entidad top level (conecta todo el sistema)
│   ├── uc/uc.vhd                                       # Unidad de Control (máquina de estados)
│   │   └── sub_modules/ramMem/ramMem.xci               # IP core: RAM de datos
│   ├── alu/alu.vhd                                     # Unidad Aritmético-Lógica
│   │   └── sub_modules/rot.vhd                         # Rotador combinacional (barrel shifter)
│   ├── pc/pc.vhd                                       # Contador de programa (top)
│   │   ├── sub_modules/myCntBinarioPl.vhd              # Contador con carga paralela (PC+1 o dirección de JMP)
│   │   └── sub_modules/pcMem/pcMem.xci                 # IP core: ROM de instrucciones
│   ├── portIO/portIO.vhd                               # Controlador de E/S registrado
│   └── uart/uart.vhd                                   # Top level de la UART
│       ├── uartTX/uartTx.vhd                           # Transmisor
│       │   └── sub_modules/
│       │       ├── myCnt.vhd                           # Temporización del baud rate
│       │       ├── mySingleModuleCnt.vhd               # Contador de bits
│       │       ├── myShiftReg_dir.vhd                  # Serializador (LSB/MSB primero)
│       │       └── SckRisingAndFallingEdgeDetector.vhd # Detector de flancos
│       └── uartRX/uartRx.vhd                           # Receptor
│           └── sub_modules/
│               ├── myCnt.vhd                           # Temporizador de muestreo (M/2)
│               ├── mySingleModuleCnt.vhd               # Contador de bits
│               ├── myShiftReg.vhd                      # Deserializador
│               └── SckRisingAndFallingEdgeDetector.vhd # Detector de flancos
├── sim/microIO_tb.vhd                                  # Testbench principal
├── coe/
│   ├── test00.coe                                      # Prueba básica de inicialización
│   ├── test01.coe                                      # Prueba de validación principal
│   └── test02.coe                                      # Caso especial de suma (operando igual a 1 literal)
└── waveform/
    ├── microIO_tb_behav.wcfg                           # Configuración de ondas por defecto
    └── microIO_tb_behaveFacundo.wcfg                   # Configuración de ondas personalizada
Documents_And_Reference_Sources/
├── Project_Guide.pdf                                   # Especificaciones del proyecto
├── microIO_2023InstructionSet.pdf                      # Set de instrucciones
└── Instruction_test01.pdf                              # Programa test01 y resultados esperados
Project_Files_&_Folders/                                # Proyecto completo de Vivado (incluye los IP cores pcMem y ramMem)
```

---

## Herramientas y Tecnologías
- Lenguaje: VHDL (Estándar IEEE 1076)
- Síntesis y Simulación: AMD Xilinx Vivado 2024.2
- Plataforma FPGA: Digilent Zybo / Arty Z7 (Zynq-7000)
- Control de Versiones: Git & GitHub

## Contribución

Toda colaboración es bienvenida. Sigue estos pasos para contribuir:

1. Realiza un fork del repositorio.
2. Crea una nueva rama para tu funcionalidad o corrección:
    - git checkout -b feature/nueva-caracteristica
3. Realiza tus cambios y haz commit:
    - git commit -m "Descripción de los cambios realizados"
4. Haz push a tu rama:
    - git push origin feature/nueva-caracteristica
5. Crea un Pull Request describiendo tus cambios.

---

## Licencia
Este proyecto está licenciado bajo la Licencia Pública General GNU v3.0. 
Puedes usar, modificar y distribuir este proyecto respetando los términos de la licencia.

---

## Autor
- Facundo Costarelli Estudiante de Ingeniería Electrónica en UTN BA

---

## Reconocimientos Y Colaboraciones
- Prof Ing Jerónimo Atencio           (Electrónica en UTN BA)
- Prof Ing Nicolas Ríos Taurási       (Electrónica en UTN BA)

**Abreviaciones:**
- UTN BA --> Universidad Tecnológica Nacional de Buenos Aires.
