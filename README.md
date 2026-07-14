# ESP GuardianOTA

Bibliothèque PlatformIO pour installer un environnement de récupération (recovery) ESP32 dans une partition `factory`. GuardianOTA fournit un portail captif et une interface Web permettant de téléverser le firmware métier dans les partitions OTA.

## Installation

### Intégration dans un projet PlatformIO

Ajoutez la bibliothèque comme dépendance Git au fichier [`platformio.ini`](https://docs.platformio.org/page/dependencies/index.html) :

```ini
[env:recovery]
platform = espressif32
board = 4d_systems_esp32s3_gen4_r8n16
framework = arduino
board_build.partitions = partitions.csv
board_upload.offset_address = 0x20000
lib_deps =
    https://github.com/kyoaku/esp-guardianota.git@develop
```

**Dépendances automatiques :** La bibliothèque inclut la dépendance `Adafruit NeoPixel` via [`library.json`](library.json) - aucune ajout manuel n'est nécessaire.

**Table de partitions :** Copiez le fichier [`examples/basic/partitions.csv`](examples/basic/partitions.csv) dans votre projet ou adaptez-la selon la taille de flash ESP32. L'offset `0x20000` correspond à la partition `recovery`.

---

### Exemple d'intégration complète

```ini
; platformio.ini - Projet avec firmware métier + recovery
[env:firmware]
platform = espressif32
board = 4d_systems_esp32s3_gen4_r8n16
framework = arduino
build_flags = 
    -D NEOPIXEL_PIN=48

lib_deps =
    https://github.com/kyoaku/esp-guardianota.git@develop

[env:recovery]
platform = espressif32
board = 4d_systems_esp32s3_gen4_r8n16
framework = arduino
build_flags = 
    -D NEOPIXEL_PIN=48
board_build.partitions = partitions.csv
board_upload.offset_address = 0x20000

lib_deps =
    https://github.com/kyoaku/esp-guardianota.git@develop
```

---

## Architecture du système GuardianOTA

### Composants principaux

- **WebServer (port 80)** : Serveur HTTP intégré pour le portail captif
- **DNSServer** : Résolution DNS locale redirigeant tous les domaines vers `/`
- **Adafruit_NeoPixel** : Indicateur LED RGB sur GPIO configurable
- **Preferences/NVS** : Stockage persistant des identifiants WiFi

### Cycle de vie du système

@startuml
title Cycle de Vie du Système GuardianOTA

actor Client as C
participant "AP Captif" as AP
participant "WiFi STA" as STA
participant "Serveur OTA" as OTA
database "Flash (16Mo)" as FLASH

C -> AP: Se connecte au point d'accès
activate AP
AP --> C: Redirection vers /
deactivate AP

C -> OTA: POST /update avec fichier .bin
activate OTA
OTA --> FLASH: Vérification byte magique 0xE9
alt Byte valide (0xE9)
    OTA --> FLASH: Écriture firmware
    else Byte invalide
    OTA --> C: Rejet du firmware
    return
end

FLASH --> OTA: Installation terminée
OTA --> C: Redémarrage automatique
deactivate OTA

C -> STA: Se connecte au réseau WiFi existant
activate STA
STA --> FLASH: Stockage identifiants NVS
STA --> C: Connexion établie
deactivate STA

@enduml

---

## Utilisation minimale

L'instanciation tient en une ligne :

```cpp
#include <Arduino.h>
#include <guardian_ota.h>

GuardianOTA guardian;

void setup() {
    guardian.setAccessPointCredentials("ESP_RECOVERY_AP", "12345678");
    guardian.begin();
}

void loop() {
    guardian.loop();
}
```

`setup()` et `loop()` restent nécessaires : ce sont les points d'entrée imposés par le framework Arduino. Pour une LED différente, utilisez par exemple `GuardianOTA guardian(48, true, 20, 20)`.

Configurez le point d'accès de récupération avant `begin()` avec `setAccessPointCredentials()`. Un mot de passe vide crée un AP ouvert ; sinon il doit comporter au moins huit caractères. Pour rejoindre aussi un Wi-Fi existant, enregistrez les identifiants avant `begin()` :

```cpp
GuardianOTA guardian;

void setup() {
    guardian.setAccessPointCredentials("ESP_RECOVERY_AP", "12345678");
    guardian.setWiFiCredentials("MonWiFi", "mon-mot-de-passe");
    guardian.begin();
}
```

Les identifiants Wi-Fi sont stockés dans la NVS de l'ESP32 et restent disponibles après un redémarrage. Les identifiants du point d'accès sont volontairement fournis par le code client à chaque démarrage. Les valeurs par défaut de la LED sont dans [`include/config.h`](include/config.h).

---

## Flux de téléversement sécurisé

@startuml
title Flux de Téléversement Sécurisé

participant "Client" as C
participant "ESP32 Recovery" as ESP
database "Partition OTA" as OTA_PART

C->ESP: POST /update (fichier .bin)
activate ESP

ESP->ESP: Vérification extension .bin
alt Extension invalide
    ESP-->>C: Erreur 400
    deactivate ESP
    return
end

ESP->OTA_PART: Update.begin()
activate OTA_PART

ESP->ESP: Lecture premier octet
if (octet == 0xE9) then
    ESP->OTA_PART: Écriture du firmware
    else
        ESP-->>C: "Not a valid ESP firmware"
        deactivate ESP
        return
    end

OTA_PART-->ESP: Update.end()
activate ESP

if (succès) then
    ESP-->>C: OK + Redémarrage
else
    ESP-->>C: FAIL
end

deactivate ESP

@enduml

---

## Organisation des partitions Flash

@startuml
title Organisation des Partitions Flash

package "Flash ESP32 (16 Mo)" {
    package "Data Section" {
        [NVS] as NVS
        note right of NVS: 0x9000-0xF000\n(6 Ko)\nIdentifiants WiFi persistants
        
        [OTADATA] as OTADATA
        note right of OTADATA: 0xF000-0x1A000\n(8 Ko)\nMétadonnées OTA
    }

    package "Application Section" {
        [Recovery] as RECOVERY
        note right of RECOVERY: 0x20000-0x1A0000\n(180 Ko)\nFirmware recovery\n\nPartition factory
        
        [OTA_0] as OTA0
        note right of OTA0: 0x1A0000-0x320000\n(180 Ko)\nFirmware métier A
        
        [OTA_1] as OTA1
        note right of OTA1: 0x320000-0x4A0000\n(180 Ko)\nFirmware métier B
    }

    package "Filesystem Section" {
        [SPIFFS] as SPIFFS
        note right of SPIFFS: 0x4A0000-End\n(~12 Mo)\nFichiers utilisateur
    }
}

@enduml

---

## Retour au mode recovery depuis l'application métier

Depuis un firmware installé dans `ota_0` ou `ota_1`, sélectionnez la partition factory avant de redémarrer :

```cpp
#include <esp_ota_ops.h>

void forceRecoveryMode() {
    const esp_partition_t* recovery = esp_partition_find_first(
        ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
    if (recovery != nullptr) {
        esp_ota_set_boot_partition(recovery);
        ESP.restart();
    }
}
```

---

## Spécifications techniques

| Paramètre | Valeur par défaut | Description |
|-----------|-------------------|-------------|
| **Pin LED** | GPIO 48 | NeoPixel RGB (configurable au constructeur) |
| **Timeout STA** | 15 secondes | Temps d'attente avant bascule en AP captif |
| **FlashDuration** | 50 ms | Durée de clignotement LED |
| **Port Web** | 80 | Port du serveur HTTP intégré |

### Configuration par défaut (config.h)

```cpp
#define WIFI_NAMESPACE "wifi_creds"
#define STA_TIMEOUT_MS 15000
#define NEOPIXEL_PIN 48
#define NEOPIXEL_COUNT 1
```

---

## Points d'attention

- **Timeout connexion STA** : 15 secondes (configurable via `STA_TIMEOUT_MS`)
- **LED par défaut** : GPIO 48 avec NeoPixel (configurable au constructeur)
- **Identifiants AP** : Stockés en mémoire volatile, non persistants entre redémarrages
- **Stockage WiFi** : Identifiants STA persistants dans NVS (`wifi_creds`)

---

## Développement de la bibliothèque

Un projet exemple complet est disponible dans [`examples/basic`](examples/basic). Depuis ce dossier, lancez `pio run` ou `pio run -t upload`; il référence la bibliothèque locale située à la racine du dépôt via une dépendance `file://`.

Distribuée sous licence MIT par Kyoaku.
