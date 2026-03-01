# ESP32 - GUARDIAN_OTA (Framework de Résilience)

## 1. Philosophie du Projet

**GuardianOTA** n'est pas une simple bibliothèque de mise à jour ; c'est un **socle de survie** (Recovery Layer) pour vos projets ESP32. 

L'idée centrale est le **cloisonnement total** : le système de secours (GuardianOTA) réside dans une partition isolée (`recovery`), tandis que votre application métier vit dans les partitions `ota_0` et `ota_1`. Si votre application métier crash, bugue ou perd sa connexion, le "Gardien" est toujours là, prêt à reprendre la main pour permettre une réparation à distance.

## 2. Architecture de Cloisonnement (Air-Gap Logiciel)

La robustesse repose sur la table de partitions (`partitions.csv`) :

*   **Partition `recovery` (Factory) :** Contient le Framework GuardianOTA. C'est l'environnement de secours "invulnérable".
*   **Partitions `ota_0` / `ota_1` (Application métier) :** Ici vit votre code final. **Liberté totale** (votre propre serveur, vos pins, votre logique).
*   **Partition `otadata` :** L'aiguilleur qui indique au bootloader sur quelle partition démarrer.


## 3. Sécurité et auto-correction

Le système intègre une double protection pour garantir l'intégrité de vos mises à jour :

### Double Filtrage des Uploads
1.  **Frontend (UI)** : Une vérification JavaScript bloque tout fichier n'ayant pas l'extension `.bin`.
2.  **Backend (Lib)** : Le framework vérifie le **Magic Byte (`0xE9`)** au tout début du transfert. Si le fichier n'est pas un binaire Espressif valide, l'upload est instantanément rejeté.

### Architecture Auto-Correctrice
Même si un fichier corrompu ou malveillant parvenait à contourner ces sécurités :
*   **Échec du Boot** : Au redémarrage, le bootloader détectera que la partition OTA ne contient pas d'application bootable valide (checksum/signature incorrects).
*   **Fallback Automatique** : Ne trouvant aucune application métier fonctionnelle, l'ESP32 se rabattra **automatiquement** sur la partition `recovery` (GuardianOTA).
*   **Réparation Infaillible** : Vous retrouverez toujours l'interface de secours pour écraser le fichier erroné par un firmware correct. **L'appareil est virtuellement impossible à "bricker".**


## 4. Comment activer le mode recovery manuellement ?

C'est une étape capitale pour le développement : comment quitter votre application principale pour revenir à l'interface de GuardianOTA et faire une nouvelle mise à jour OTA ?

### Méthode : La fonction `forceRecoveryMode()`
Ajoutez ce snippet dans votre application principale (`ota_0`/`ota_1`). Vous pouvez alors déclencher le retour en secours via n'importe quel événement.

```cpp
#include "esp_ota_ops.h"

// Fonction à copier-coller dans votre application principale (OTA_0 ou OTA_1)
void forceRecoveryMode() {
    const esp_partition_t* factory_partition = esp_partition_find_first(
        ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, NULL
    );

    if (factory_partition != NULL) {
        // Indique au bootloader de démarrer sur la partition Recovery au prochain reboot
        esp_ota_set_boot_partition(factory_partition);
        ESP.restart();
    }
}
```

### Exemples d'usages concrets :

#### A. Via un bouton physique "Maintenance"
Utile pour un accès direct sur l'appareil sans passer par le réseau.
```cpp
void setup() {
    pinMode(14, INPUT_PULLUP); // Bouton relié au GPIO 14
    if (digitalRead(14) == LOW) {
        forceRecoveryMode(); // On force le mode recovery si le bouton est pressé
    }
}
```

#### B. Via votre propre interface Web (Admin Dashboard)
Si vous avez créé votre propre serveur web dans l'application principale, vous pouvez ajouter une route pour déclencher le mode recovery à distance.
```cpp
// Exemple avec WebServer.h
server.on("/admin/maintenance", HTTP_GET, []() {
    server.send(200, "text/plain", "Rebooting to Recovery Mode...");
    delay(1000);
    forceRecoveryMode();
});
```

## 5. Cycle de Vie et Fonctionnement

### Étape 1 : Le Flashage Initial ("Le Socle")
Flashez GuardianOTA une seule fois sur la partition de secours :
```bash
# Dans platformio.ini
board_upload.offset_address = 0x20000
# Commande de flash
pio run -t upload
```

### Étape 2 : L'Installation de l'Application
L'ESP32 démarre sur GuardianOTA. Connectez-vous au Wi-Fi `ESP_RECOVERY_AP` (Portail Captif automatique) et uploadez votre `firmware.bin` métier via l'interface web.

## 6. Interface et Indicateurs d'État

GuardianOTA utilise une LED pour communiquer son état de survie :

*   **🟡 Jaune (Flash court) :** Recherche active du Wi-Fi local.
*   **🔵 Bleu (Clignotement lent) :** Mode Point d'Accès (AP) actif. **Portail Captif** prêt.
*   **🟢 Vert (Fixe) :** Connecté ! (Wi-Fi OK ou utilisateur présent sur le portail captif).

## 7. Configuration (main.cpp du Recovery)

```cpp
// Pin, Mode RGB, Luminosité (0-255), Durée du flash (ms)
GuardianOTA ota_system(48, true, 20, 20); 

void setup() {
    ota_system.begin(); 
}

void loop() {
    ota_system.loop(); 
}
```

## 8. Structure du Projet

- **/src & /include :** Le cœur du framework de résilience.
- **partitions.csv :** La définition vitale pour séparer le secours du métier.
- **platformio.ini :** Ciblage de la partition `recovery` (0x20000).

---
Distribué sous licence MIT par **Kyoaku**.
Lien GitHub : [https://github.com/kyoaku/esp-guardianota](https://github.com/kyoaku/esp-guardianota)
