# Texto traducido - Structure of BMP file.pdf

**Estructura de un archivo BMP**

Departamento de Sistemas Microelectrónicos, Facultad de Electrónica, Telecomunicaciones e Informática, Universidad Tecnológica de Gdansk.
Fuente: http://www.ue.eti.pg.gda.pl/fpgalab/ (consultada el 14/8/2022).

Un archivo de mapa de bits guardado en RAM o en ROM contiene un encabezado, que se debe omitir (no lo verificamos: suponemos que el mapa de bits ya tiene el formato requerido). Después del encabezado está la sección de datos, con la información de los colores de los píxeles.

Un solo byte (8 bits) contiene el color de dos píxeles: los 4 bits más significativos corresponden al píxel de la izquierda y los 4 menos significativos, al de la derecha. El color se codifica como una dirección de 4 bits de la tabla de colores, que se encuentra en el encabezado del BMP. La tabla de colores del archivo de este ejercicio tiene la siguiente estructura (parámetros: bits por píxel = 4, NumColors = 16):

*Fig. 1: tabla de colores.*

El orden de los píxeles en el archivo BMP es de izquierda a derecha y de abajo hacia arriba: el primer píxel es el de la esquina inferior izquierda de la imagen. En una primera aproximación, la imagen se puede mostrar invertida, solo para probar la lectura de los datos de la memoria.

Cada línea se completa con ceros al final, para que su longitud sea un múltiplo de 32 bits. En este ejemplo no hace falta completar, porque cada línea tiene 256 píxeles, es decir, exactamente 32 grupos de 32 bits.

*Fig. 2: estructura del archivo BMP.*
