/**
 * @file main.cpp
 * @author Kyoaku
 * @brief Main entry point for the ESP32 Guardian OTA template.
 * 
 * Copyright (c) 2026 Kyoaku
 * 
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <Arduino.h>
#include "guardian_ota.h"

GuardianOTA ota_system;

void setup()
{
    ota_system.begin();
}

void loop()
{
    ota_system.loop();
}
