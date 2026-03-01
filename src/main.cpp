#include <Arduino.h>
#include "guardian_ota.h"

/**
 * Paramètres du constructeur GuardianOTA :
 * 1. Pin de la LED (ex: 48 pour NeoPixel S3)
 * 2. est-ce une LED RGB NeoPixel ? (true/false)
 * 3. Luminosité (0-255)
 * 4. Durée du flash en millisecondes (ex: 20ms pour économiser l'énergie)
 */
GuardianOTA ota_system(48, true, 10, 200); 

void setup()
{
    // La lib gère l'initialisation série et les délais
    ota_system.begin();
}

void loop()
{
    ota_system.loop();
}
