# ESP GuardianOTA - Architecture Technique

## Vue d'ensemble

**ESP GuardianOTA** est une bibliothèque PlatformIO pour créer un firmware de récupération (recovery) ESP32, permettant l'installation OTA de firmwares métier avec support A/B update.

---

## Structure du Projet

```
esp-guardianota/
├── include/
│   ├── config.h              # Configuration (pin LED 48, timeout 15s)
│   └── guardian_ota.h        # Déclaration de la classe GuardianOTA
├── src/
│   └── guardian_ota.cpp      # Implémentation complète (~260 lignes)
├── library.json              # Métadonnées (MIT, dépendance NeoPixel)
├── README.md                 # Documentation d'utilisation
└── examples/basic/           # Projet exemple complet
    ├── platformio.ini        # Configuration PlatformIO
    └── src/main.cpp          # Point d'entrée de démonstration
```

---

## Architecture Technique

### Composants Principaux

- **WebServer (port 80)** : Serveur HTTP intégré pour le portail captif
- **DNSServer** : Résolution DNS locale redirigeant tous les domaines vers `/`
- **Adafruit_NeoPixel** : Indicateur LED RGB sur GPIO 48
- **Preferences/NVS** : Stockage persistant des identifiants WiFi

### Flux d'Exécution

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

## Sécurité & Validation

### Contrôles de Sécurité

- **Byte magique 0xE9** : Vérification obligatoire au début du firmware (signature Espressif)
- **Validation longueur mot de passe** : Minimum 8 caractères pour l'AP
- **Extension fichier .bin** : Restriction stricte dans le portail web

### Schéma de Validation Firmware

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

## Partitions Flash (16 Mo total)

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

## Spécifications Techniques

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

*Document généré automatiquement - ESP GuardianOTA v1.0.0*
