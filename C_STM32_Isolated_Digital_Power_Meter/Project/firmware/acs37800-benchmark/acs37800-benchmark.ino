/*!
 * @file    acs37800-benchmark.ino
 * @brief   Prueba de lectura de un sensor analógico acs37800.
 * @author  Enzo Belmonte <ebelmonte@frba.utn.edu.ar>
 * @date    2026-05-29
 * @details Para compilar, linkear y ejecutar: Ver README.md
 */
#include <Wire.h>
#include "SparkFun_ACS37800_Arduino_Library.h"

ACS37800 acs;

void setup()
{
    Serial.begin(115200);

    Wire.begin(21, 22);

    if (!acs.begin())
    {
        Serial.println("ACS37800 no encontrado");

        while (1);
    }

    Serial.println("ACS37800 OK");
}

void loop()
{
    float voltage = acs.getVrms();
    float current = acs.getIrms();
    float power   = acs.getActivePower();

    Serial.print("Vrms: ");
    Serial.print(voltage);
    Serial.println(" V");

    Serial.print("Irms: ");
    Serial.print(current);
    Serial.println(" A");

    Serial.print("Potencia: ");
    Serial.print(power);
    Serial.println(" W");

    Serial.println("----------------");

    delay(1000);
}