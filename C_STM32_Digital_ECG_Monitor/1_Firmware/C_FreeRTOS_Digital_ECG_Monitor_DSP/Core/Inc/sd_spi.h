/**
 ******************************************************************************
 * @file    sd_spi.h
 * @brief   ESP: Driver minimo de tarjeta SD/SDHC/SDXC en modo SPI.
 *
 * @details Conexionado (lector microSD del shield):
 *          | Senal | Pin MCU | Funcion              |
 *          |-------|---------|----------------------|
 *          | SCK   | PA5     | SPI1 reloj           |
 *          | MISO  | PA6     | SPI1 dato SD -> MCU  |
 *          | MOSI  | PA7     | SPI1 dato MCU -> SD  |
 *          | CS    | PB6     | seleccion (activo 0) |
 *
 *          Secuencia de inicializacion (SD Physical Layer Spec., modo SPI):
 *          @verbatim
 *          >= 74 clocks con CS alto (a <= 400 kHz)
 *          CMD0  (GO_IDLE_STATE)      -> R1 = 0x01: la tarjeta entra en modo SPI
 *          CMD8  (SEND_IF_COND 0x1AA) -> eco 0x1AA: tarjeta v2 (si no, v1)
 *          CMD55 + ACMD41 (HCS = 1)   -> repetir hasta R1 = 0x00 (lista)
 *          CMD58 (READ_OCR)           -> bit CCS: SDHC/SDXC (direccion por bloque)
 *          CMD16 (512)                -> solo SDSC: bloque de 512 bytes
 *          reloj SPI a 10,5 MHz
 *          @endverbatim
 *          Lectura: CMD17 + token 0xFE + 512 bytes + CRC.
 *          Escritura: CMD24 + token 0xFE + 512 bytes + CRC + respuesta 0x05.
 *
 * @author  Grupo TD II - UTN FRBA
 * ENG: Minimal driver for SD/SDHC/SDXC cards in SPI mode.
 * Wiring (microSD reader of the shield): SCK -> PA5 (SPI1 clock), MISO -> PA6 (data SD -> MCU),
 * MOSI -> PA7 (data MCU -> SD), CS -> PB6 (select, active low).
 * Initialization (SD Physical Layer Spec., SPI mode): >= 74 clocks with CS high (<= 400 kHz); CMD0
 * -> R1 = 0x01, SPI mode; CMD8 (0x1AA) -> echo: v2 card (if not, v1); CMD55 + ACMD41 (HCS = 1) ->
 * repeat until R1 = 0x00 (ready); CMD58 -> CCS bit: SDHC/SDXC (block addressing); CMD16 (512) only
 * on SDSC; SPI clock to 10.5 MHz.
 * Read: CMD17 + token 0xFE + 512 bytes + CRC. Write: CMD24 + token 0xFE + 512 bytes + CRC +
 * response 0x05.
 ******************************************************************************
 */
#ifndef INC_SD_SPI_H_
#define INC_SD_SPI_H_

#include "main.h"
#include <stdint.h>

/** ESP: Tipo de tarjeta detectado en la inicializacion.
 * ENG: Card type detected during initialization. */
typedef enum
{
    SD_TYPE_UNKNOWN = 0,   /**< ESP: Sin inicializar o no reconocida. | ENG: Not initialized or not recognized. */
    SD_TYPE_SDSC,          /**< ESP: Capacidad estandar (<= 2 GB): direccion en bytes. | ENG: Standard capacity (<= 2 GB): byte addressing. */
    SD_TYPE_SDHC           /**< ESP: Alta capacidad (SDHC/SDXC): direccion en bloques. | ENG: High capacity (SDHC/SDXC): block addressing. */
} SD_CardType;

/** ESP: Tipo de la tarjeta insertada (lo completa SD_Init).
 * ENG: Type of the inserted card (filled in by SD_Init). */
extern SD_CardType g_sd_type;

/**
 * @brief  ESP: Inicializa la tarjeta en modo SPI.
 * @return 0 = OK; 1..6 = paso que fallo (1 CMD0, 2 CMD8, 3 ACMD41 v2,
 *         4 CMD58, 5 ACMD41 v1, 6 CMD16).
 * ENG: Initializes the card in SPI mode.
 * Returns 0 = OK; 1..6 = step that failed (1 CMD0, 2 CMD8, 3 ACMD41 v2, 4 CMD58, 5 ACMD41 v1, 6
 * CMD16).
 */
uint8_t SD_Init(void);

/**
 * @brief  ESP: Lee un sector de 512 bytes.
 * @param  sector  Numero de sector (LBA).
 * @param  buff    Destino de 512 bytes.
 * @return 0 = OK; 1 = comando rechazado; 2 = no llego el token de datos.
 * ENG: Reads one 512-byte sector.
 * sector: sector number (LBA). buff: 512-byte destination.
 * Returns 0 = OK; 1 = command rejected; 2 = the data token did not arrive.
 */
uint8_t SD_ReadBlock(uint32_t sector, uint8_t *buff);

/**
 * @brief  ESP: Escribe un sector de 512 bytes.
 * @param  sector  Numero de sector (LBA).
 * @param  buff    Origen de 512 bytes.
 * @return 0 = OK; 1 = comando rechazado; 2 = dato rechazado; 3 = tarjeta ocupada.
 * ENG: Writes one 512-byte sector.
 * sector: sector number (LBA). buff: 512-byte source.
 * Returns 0 = OK; 1 = command rejected; 2 = data rejected; 3 = card busy.
 */
uint8_t SD_WriteBlock(uint32_t sector, const uint8_t *buff);

#endif /* INC_SD_SPI_H_ */
