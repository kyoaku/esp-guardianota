# ESP GuardianOTA

Bibliothèque PlatformIO pour installer un environnement de récupération ESP32 dans
une partition `factory`. GuardianOTA fournit un portail captif et une interface Web
permettant de téléverser le firmware métier dans les partitions OTA.

## Installation

Ajoutez la dépendance Git au `platformio.ini` de votre projet de récupération :

```ini
[env:recovery]
platform = espressif32
board = 4d_systems_esp32s3_gen4_r8n16
framework = arduino
board_build.partitions = partitions.csv
board_upload.offset_address = 0x20000
lib_deps =
    https://github.com/kyoaku/esp-guardianota.git
```

`library.json` déclare automatiquement la dépendance `Adafruit NeoPixel` : elle
ne doit donc pas être ajoutée séparément.

Copiez aussi la table de partitions fournie par
[`examples/basic/partitions.csv`](examples/basic/partitions.csv) dans votre projet,
ou adaptez-la à la taille de flash de votre carte. L'offset `0x20000` correspond à
la partition `recovery` de cette table.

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

`setup()` et `loop()` restent nécessaires : ce sont les points d'entrée imposés
par le framework Arduino. Pour une LED différente, utilisez par exemple
`GuardianOTA guardian(48, true, 20, 20);`.

Configurez le point d'accès de récupération avant `begin()` avec
`setAccessPointCredentials()`. Un mot de passe vide crée un AP ouvert ; sinon il
doit comporter au moins huit caractères. Pour rejoindre aussi un Wi-Fi existant,
enregistrez les identifiants avant `begin()` :

```cpp
GuardianOTA guardian;

void setup() {
    guardian.setAccessPointCredentials("ESP_RECOVERY_AP", "12345678");
    guardian.setWiFiCredentials("MonWiFi", "mon-mot-de-passe");
    guardian.begin();
}
```

Les identifiants Wi-Fi sont stockés dans la NVS de l'ESP32 et restent disponibles
après un redémarrage. Les identifiants du point d'accès sont volontairement fournis
par le code client à chaque démarrage. Les valeurs par défaut de la LED sont dans
[`include/config.h`](include/config.h).

## Retour au mode recovery depuis l'application métier

Depuis un firmware installé dans `ota_0` ou `ota_1`, sélectionnez la partition
factory avant de redémarrer :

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

## Développement de la bibliothèque

Un projet exemple complet est disponible dans [`examples/basic`](examples/basic).
Depuis ce dossier, lancez `pio run` ou `pio run -t upload`; il référence la
bibliothèque locale située à la racine du dépôt via une dépendance `file://`.

Distribué sous licence MIT par Kyoaku.
