# ESP32 - GUARDIAN_OTA [ WORK IN PROGRESS ]

## 1. Vue d'ensemble

Ce projet est un template de base pour une application ESP32 conçue autour d'un système de mise à jour à distance (OTA - Over-The-Air) robuste et sécurisé. Il implémente une architecture à plusieurs niveaux de sûreté pour garantir qu'un appareil sur le terrain ne puisse quasiment jamais être rendu inopérable ("brické") suite à une mise à jour logicielle.

L'objectif est de fournir une base solide et fiable pour des projets professionnels et industriels.

## 2. Architecture et Concepts Clés

La robustesse de ce système repose sur une organisation spécifique des partitions de la flash et une logique de démarrage intelligente.

### 2.1. Organisation des Partitions

Nous utilisons une table de partition personnalisée (`partitions.csv`) pour créer plusieurs zones distinctes dans la mémoire flash :

```csv
# Name,   Type, SubType, Offset,   Size
nvs,       data, nvs,     0x9000,   0x6000     ; Pour le stockage non-volatile (ex: config wifi)
otadata,   data, ota,     0xF000,   0x2000     ; Mémorise quelle application OTA doit démarrer
recovery,  app,  factory, 0x20000,  0x180000   ; Application de SECOURS (failsafe)
ota_0,     app,  ota_0,   0x1A0000, 0x180000   ; Partition pour l'application principale (version A)
ota_1,     app,  ota_1,   0x320000, 0x180000   ; Partition pour l'application principale (version B)
spiffs,    data, spiffs,  0x4A0000, 0xB60000   ; Système de fichiers
```

- **`recovery` (subtype: factory):** Contient un firmware minimaliste dont le seul but est de permettre une mise à jour via une interface web. C'est le dernier recours.
- **`ota_0` / `ota_1`:** Deux partitions interchangeables pour l'application principale. Pendant qu'une version tourne sur `ota_0`, la mise à jour se fait sur `ota_1`, et vice-versa.
- **`otadata`:** Une petite partition qui agit comme un "aiguilleur" pour le bootloader, lui indiquant s'il doit démarrer sur `ota_0` ou `ota_1`.

### 2.2. Logique de Démarrage et Failsafe

Le système est conçu avec plusieurs couches de sécurité :

1.  **Démarrage Normal :** Le bootloader consulte `otadata` et lance l'application principale valide (`ota_0` ou `ota_1`).
2.  **Échec de Mise à Jour (Rollback) :** Si une nouvelle mise à jour est défectueuse et provoque des crashs répétés (détectés par le watchdog), le bootloader le constate car le firmware n'a pas pu se marquer comme "valide". Il **revient automatiquement** à la version précédente qui fonctionnait.
3.  **Échec Critique (Fallback) :** Dans le cas extrême où `ota_0` et `ota_1` sont toutes les deux corrompues, le bootloader ne trouve aucune application valide. Il se rabat alors sur l'application de type `factory` : notre partition **`recovery`**.

## 3. Fonctionnement

### 3.1. Premier Flashage

Lors du tout premier flashage de l'ESP32, le firmware de ce projet est écrit spécifiquement sur la partition `recovery`. Le fichier `platformio.ini` est configuré pour cela :

```ini
board_build.partitions = partitions.csv
#flash in Recovery_partition
upload_flags = --offset 0x20000
```

Au premier démarrage, comme `ota_0` et `ota_1` sont vides, le bootloader se rabat immédiatement sur `recovery` et lance ce firmware.

### 3.2. Le Mode "Recovery"

Le firmware de la partition `recovery` est une application de secours :
1.  Il essaie de se connecter au Wi-Fi.
2.  En cas d'échec, il crée son propre Point d'Accès (AP) auquel vous pouvez vous connecter.
3.  Il lance un serveur web sur le port 80.
4.  En accédant à l'adresse IP de l'ESP32, vous verrez une page web simple "ESP Recovery" avec un formulaire pour téléverser un nouveau fichier de firmware (`.bin`).

### 3.3. Mise à Jour OTA

Depuis l'interface web du mode `recovery` (qui est le firmware actuellement en cours d'exécution), vous pouvez flasher votre première application "principale" :
1.  Compilez votre firmware principal.
2.  Via le formulaire web, téléversez le fichier `firmware.bin` généré.
3.  Le firmware de `recovery` va écrire ce binaire dans la partition `ota_0` (ou `ota_1` si `ota_0` est déjà utilisée).
4.  Une fois l'upload terminé, l'ESP32 redémarre. Le bootloader voit que la partition avec le nouveau firmware est maintenant valide et démarre dessus.

Le même processus s'applique pour les mises à jour suivantes (de `ota_0` vers `ota_1`, et vice-versa).

## 4. Comment Utiliser ce Projet / Intégration du Module GuardianOTA

Ce projet sert désormais de **template** et de **Module GuardianOTA** pour vos futurs projets ESP32. Il démontre une architecture robuste et fournit les composants réutilisables.

### Prérequis
- [PlatformIO IDE](https://platformio.org/)

### 4.1. Utilisation du Projet en Standalone (comme exemple)

Pour compiler et flasher ce projet tel quel (ce qui installera le firmware de secours sur la partition `recovery`):

1.  **Clonez ou téléchargez ce projet.**
2.  **Ouvrez le projet dans PlatformIO.**
3.  **Compilez et flashez sur la partition `recovery` :**
    ```bash
    pio run -t upload
    ```
    Cela va flasher le firmware de secours sur votre ESP32 à l'adresse `0x20000`.
4.  **Flashing de votre première application principale via OTA :**
    - À ce stade, le firmware de `recovery` tourne sur l'ESP32. Connectez-vous à son adresse IP.
    - Compilez votre application (par exemple, le code modifié de ce projet) SANS la flasher directement :
    ```bash
    pio run
    ```
    - Cherchez le binaire généré dans le répertoire `.pio/build/<NOM_ENVIRONNEMENT_DE_LA_CARTE>/firmware.bin` (remplacez `<NOM_ENVIRONNEMENT_DE_LA_CARTE>` par le nom de votre carte, ex: `4d_systems_esp32s3_gen4_r8n16`).
    - Via l'interface web de `recovery`, téléversez ce fichier `firmware.bin`.
    - L'appareil redémarrera sur votre nouvelle application dans la partition `ota_0`.

### 4.2. Intégration du Module GuardianOTA dans un Nouveau Projet

Pour bénéficier de cette architecture robuste dans un nouveau projet ESP32, suivez ces étapes :

1.  **Copiez les Fichiers du Module :**
    *   Copiez le fichier `include/guardian_ota.h` depuis ce projet vers le dossier `include/` de votre nouveau projet.
    *   Copiez le fichier `src/guardian_ota.cpp` depuis ce projet vers le dossier `src/` de votre nouveau projet.
    *   Copiez le fichier `partitions.csv` depuis ce projet vers la racine de votre nouveau projet.

2.  **Modifiez votre `platformio.ini` :**
    Ouvrez le fichier `platformio.ini` de votre nouveau projet et ajoutez ou modifiez les lignes suivantes sous votre section `[env:...]` pour la carte ESP32 ciblée :

    ```ini
    board_build.partitions = partitions.csv
    upload_flags = --offset 0x20000
    lib_deps =
        # Ajoutez cette ligne si vous ne l'avez pas déjà (nécessaire pour WebServer)
        https://github.com/espressif/arduino-esp32.git#2.0.14
        # Ajoutez les autres dépendances de votre projet ici
    ```
    *   `board_build.partitions = partitions.csv` : Indique à PlatformIO d'utiliser la table de partition personnalisée. **C'est crucial pour l'architecture de résilience.**
    *   `upload_flags = --offset 0x20000` : Ces flags sont nécessaires pour flasher initialement votre firmware dans la partition `recovery` (adresse `0x20000`). Une fois que le premier firmware est flashé en recovery, les mises à jour suivantes se feront par OTA dans les partitions `ota_0` ou `ota_1`.
    *   `lib_deps` : Assurez-vous d'avoir la bibliothèque `arduino-esp32` dans vos dépendances, car elle contient la classe `WebServer` utilisée par le module `GuardianOTA`.

3.  **Utilisation dans votre `main.cpp` :**
    Votre fichier `src/main.cpp` du nouveau projet sera très simple. Il inclura la classe `GuardianOTA`, l'instanciera et appellera ses méthodes `begin()` et `loop()` :

    ```cpp
    #include <Arduino.h>
    #include "guardian_ota.h"

    GuardianOTA guardian_ota_system;

    void setup() {
        // Initialisation de la communication série et du système OTA.
        // La gestion du WiFi et du serveur web pour l'OTA est gérée par guardian_ota_system.begin().
        guardian_ota_system.begin();

        // --- Votre code d'initialisation spécifique à l'application ira ici ---
        // Par exemple :
        // pinMode(LED_BUILTIN, OUTPUT);
    }

    void loop() {
        // Gère les requêtes du serveur web pour l'OTA.
        guardian_ota_system.loop();

        // --- Votre boucle principale d'application ira ici ---
        // Par exemple :
        // digitalWrite(LED_BUILTIN, HIGH);
        // delay(1000);
        // digitalWrite(LED_BUILTIN, LOW);
        // delay(1000);
    }
    ```

4.  **Processus de Flashage pour le Nouveau Projet :**

    *   **Premier Flashage (`recovery` firmware) :**
        *   Compilez et téléchargez votre nouveau projet pour la première fois en utilisant les `upload_flags` définis dans `platformio.ini`.
        *   ```bash
            pio run -t upload
            ```
        *   Cela installera votre application (le firmware de secours intégré avec votre `main.cpp`) dans la partition `recovery`.

    *   **Mises à Jour OTA Ultérieures :**
        *   Une fois que votre ESP32 fonctionne avec le firmware `recovery`, vous pouvez effectuer des mises à jour OTA.
        *   Modifiez votre code d'application.
        *   Compilez votre nouveau firmware (SANS le flasher directement) :
            ```bash
            pio run
            ```
        *   Localisez le fichier `.bin` généré dans votre dossier `.pio/build/<NOM_ENVIRONNEMENT_DE_LA_CARTE>/firmware.bin`.
        *   Accédez à l'adresse IP de votre ESP32 dans un navigateur web (soit via le réseau WiFi configuré, soit via son Point d'Accès de secours `AP_SSID`) et utilisez le formulaire d'upload pour téléverser le nouveau `firmware.bin`.
        *   L'appareil redémarrera avec votre application mise à jour.

## 5. Évolutions Possibles (Qualité Industrielle)

Cette architecture est une fondation robuste. Pour une utilisation en production industrielle, les améliorations suivantes sont recommandées :

- **Signature du Firmware :** Signez cryptographiquement vos binaires pour que l'ESP32 ne puisse accepter que des mises à jour authentiques et non modifiées.
- **Communication Sécurisée (HTTPS) :** Protégez le transfert du firmware en utilisant une connexion chiffrée TLS sur le serveur web de mise à jour.
- **Auto-tests Avancés :** Dans votre application principale, avant de vous marquer comme "valide", effectuez des tests critiques (connexion à vos serveurs, lecture de capteurs importants, etc.) pour garantir une mise à jour 100% fonctionnelle.

## 6. Structure du Projet

- **/src:** Fichiers sources `.cpp` de l'application, incluant `main.cpp` et `guardian_ota.cpp`.
- **/include:** Fichiers d'en-tête `.h` correspondants, incluant `guardian_ota.h`.
- **/lib:** Pour les bibliothèques spécifiques au projet.
- **platformio.ini:** Fichier de configuration principal de PlatformIO.
- **partitions.csv:** Définition de la table des partitions.

## 7. Licence

Ce projet est distribué sous la licence MIT par **Kyoaku**. Voir le fichier [LICENSE](LICENSE) pour plus de détails. Vous êtes libre de vous approprier le projet, de l'améliorer et d'y contribuer.
