# Intérprete de Comandos UART para LED con STM32 y FreeRTOS

[English](README_ENG.md) | **Español**

**Descripción Breve:**
Programa que recibe comandos de texto desde una PC por el puerto serie, verifica que sean correctos y cambia el parpadeo de un LED. El trabajo se reparte entre tres tareas de FreeRTOS que no gastan procesador mientras esperan un comando. Ejercicio individual de Técnicas Digitales II, Ingeniería Electrónica, UTN BA, 2026.

---

## Tabla de Contenidos
1. [Qué hace](#qué-hace)
2. [Cómo funciona](#cómo-funciona)
3. [Decisiones de diseño](#decisiones-de-diseño)
4. [Casos de prueba](#casos-de-prueba)
5. [Habilidades](#habilidades)
6. [Contenido de la carpeta](#contenido-de-la-carpeta)
7. [Instalación y Uso](#instalación-y-uso)
8. [Problemas Comunes](#problemas-comunes)
9. [Contribución](#contribución)
10. [Licencia](#licencia)
11. [Autor](#autor)
12. [Reconocimientos](#reconocimientos)

---

## Qué hace
Desde una terminal serie, el usuario envía un comando con dos tiempos en milisegundos:

```text
LEDE 0500 LEDA 1500
```

`LEDE` es el tiempo que el LED queda **encendido** y `LEDA` el que queda **apagado**. En el ejemplo, el LED está medio segundo encendido y un segundo y medio apagado.

- Si el comando es correcto, la placa lo aplica en el momento y devuelve el mismo texto como confirmación.
- Si hay cualquier error, la placa responde `ERROR` y el LED sigue con el parpadeo anterior.

Es una versión chica de un problema muy común en la industria: recibir órdenes de otro equipo, **no confiar nunca en que estén bien formadas** y responder sin frenar el resto del programa.

---

## Cómo funciona

```mermaid
flowchart LR
    PC[PC<br/>terminal serie] -- 9600 baudios --> DMA[USART2 + DMA<br/>byte a byte]
    DMA -- interrupción --> Q1[(Cola de bytes)]
    Q1 --> R[Tarea de recepción<br/>arma el mensaje]
    R -- mensaje listo --> P[Tarea de procesamiento<br/>valida y responde]
    P -- buffer libre --> R
    P -- eco o ERROR --> PC
    P --> Q2[(Cola de tiempos)]
    Q2 --> L[Tarea del LED<br/>parpadeo]
```

| Tarea | Prioridad | Función |
| :--- | :---: | :--- |
| `Task_Recepcion` | Alta | Toma los bytes de la cola y los guarda hasta que llega el carácter final (`\r`) |
| `Task_Procesamiento` | Baja | Compara el mensaje con el formato esperado, responde y envía los tiempos nuevos |
| `Task_LED` | Alta | Prende y apaga el LED con los últimos tiempos válidos |

El código está en [main.c](Program/Core/Src/main.c), comentado en español e inglés.

---

## Decisiones de diseño

| Decisión | Motivo |
| :--- | :--- |
| **Recepción por DMA y cola** | La interrupción solo pone el byte en la cola. No se pierde ninguno mientras trabaja otra tarea |
| **Validación contra una plantilla** (`LEDE #### LEDA ####\r`) | Una sola función revisa largo, letras, espacios y dígitos. Cambiar el formato es cambiar una línea |
| **Dos semáforos** | Uno avisa que hay un mensaje completo y el otro devuelve el buffer, así un mensaje nuevo nunca pisa al que se está leyendo |
| **La tarea del LED espera en su cola con un tiempo límite** | El límite es el tiempo de encendido o apagado. Si llega un comando nuevo, se aplica enseguida, sin esperar a que termine el ciclo |
| **Control de mensajes demasiado largos** | Los bytes de más se descartan y el mensaje se rechaza, sin escribir fuera de la memoria del buffer |

---

## Casos de prueba
Comportamiento esperado del programa, con los casos de la [consigna](Documents/ESP_Assignment_UART_FreeRTOS.pdf):

| Comando enviado | Respuesta | LED |
| :--- | :--- | :--- |
| `LEDE 1000 LEDA 1000` | El mismo texto | 1 s encendido, 1 s apagado |
| `LEDE 0100 LEDA 0900` | El mismo texto | Destello corto cada segundo |
| `LEDE 0001 LEDA 0001` | El mismo texto | Parece siempre prendido, con menos brillo |
| `LEDE 0000 LEDA 0000` | El mismo texto | Apagado |
| `LEDE 100 LEDA 1000` | `ERROR` | No cambia, falta un dígito |
| `LEDE XXXX LEDA 1000` | `ERROR` | No cambia, hay letras en lugar de dígitos |

Este ejercicio no tiene fotos ni videos: el resultado es un LED que parpadea y el texto de la terminal.

---

## Habilidades
- División de un problema en tareas de tiempo real con FreeRTOS.
- Comunicación entre tareas e interrupciones con colas y semáforos binarios.
- Recepción por UART con DMA circular.
- Diseño de un protocolo de texto, validación de entradas y protección contra desbordes.

---

## Contenido de la carpeta

| Carpeta | Contenido |
| :--- | :--- |
| [Program](Program) | Proyecto completo de STM32CubeIDE |
| [Documents](Documents) | Consigna de la cátedra, en español e inglés |

---

## Instalación y Uso

**Requisitos Previos:** placa NUCLEO-F446RE, [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html) y una terminal serie como [PuTTY](https://www.putty.org/).

1. Cloná el repositorio:

```bash
git clone https://github.com/FacundoCostarelli/University_Projects.git
cd "University_Projects/C_FreeRTOS_UART_LED_Command_Parser"
```

2. En STM32CubeIDE, elegí *File > Import > Existing Projects into Workspace*, seleccioná la carpeta `Program`, compilá y presioná *Run*.
3. Abrí el puerto serie de la placa: **9600 baudios, 8 bits de datos, sin paridad, 1 bit de parada**.
4. Escribí `LEDE 0500 LEDA 1500` y presioná Enter. No hace falta cablear nada: la placa usa el cable USB y su propio LED verde (LD2).

---

## Problemas Comunes
1. **No hay respuesta:** la terminal tiene que enviar un retorno de carro (`\r`) al presionar Enter.
2. **Desde el segundo comando responde ERROR:** la terminal envía `\r\n`. Configurala para que envíe solo `\r`.
3. **Caracteres extraños:** revisá que la velocidad sea 9600 baudios.

---

## Contribución
Las contribuciones son bienvenidas: hacé un fork del repositorio, creá una rama, guardá tus cambios y abrí un pull request que los describa.

---

## Licencia
Este proyecto está licenciado bajo la Licencia Pública General GNU v3.0. Ver el archivo [LICENSE](../LICENSE). El material de terceros conserva sus propios términos: HAL de STM32 (BSD-3-Clause), CMSIS (Apache-2.0), FreeRTOS (MIT) y la consigna de la cátedra.

---

## Autor
- Facundo Costarelli

---

## Reconocimientos
- Cátedra de Técnicas Digitales II, UTN BA, autora de la consigna.

**Abreviaturas:** DMA: acceso directo a memoria. LED: diodo emisor de luz. RTOS: sistema operativo de tiempo real. UART: transmisor-receptor asíncrono universal. UTN BA: Universidad Tecnológica Nacional, Facultad Regional Buenos Aires.
