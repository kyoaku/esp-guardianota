# Points d'Attention et Implémentation - ESP GuardianOTA

## ⚠️ Points d'Attention

### 1. Timeout Connexion STA (Station Mode)
- **Valeur par défaut** : 15 secondes (`STA_TIMEOUT_MS`)
- **Comportement** : Si la connexion au réseau WiFi existant échoue dans le délai, le système bascule automatiquement en mode AP captif pour permettre aux clients recovery de se connecter.
- **Configuration** : Ajustable via `#define STA_TIMEOUT_MS` dans [`include/config.h`](include/config.h)

### 2. LED Indicateur (GPIO Configurable)
- **Pin par défaut** : GPIO 48 (`NEOPIXEL_PIN`)
- **Type** : NeoPixel RGB avec support mode simple LED monochrome
- **Comportement d'état** :
  - Vert (0, 255, 0) : Mode STA connecté ou AP actif avec clients connectés
  - Rouge clignotant (0, 0, 255) : Tentative de connexion échouée / mode AP sans client
  - Orange clignotant (255, 150, 0) : Connexion STA en cours d'initialisation
- **Configuration** : Ajustable via `#define NEOPIXEL_PIN` dans [`include/config.h`](include/config.h)

### 3. Identifiants AP Volatils
- **Comportement** : Les identifiants du point d'accès recovery (SSID et mot de passe) sont stockés en mémoire volatile, non persistants entre redémarrages.
- **Impact** : Un nouveau démarrage nécessite l'appel explicite `guardian.setAccessPointCredentials()` avant `begin()`.

### 4. Stockage WiFi Persistant
- **Mécanisme** : Identifiants STA (réseau cible) stockés dans NVS (`wifi_creds` namespace).
- **Avantage** : Persistance entre redémarrages, évite de reconfigurer manuellement le réseau après chaque mise à jour.

### 5. Firmware Métier - Byte Magique Obligatoire
- **Requis** : Le premier octet du firmware métier doit être `0xE9` (byte magique Espressif).
- **Vérification** : Exécutée en ligne (`UPLOAD_FILE_WRITE`) avant l'initialisation de Update.begin().
- **Conséquence d'échec** : Rejet immédiat, pas d'écriture dans la partition OTA.

---

## 📝 Points d'Implémentation Notables (guardian_ota.cpp)

### 1. Vérification Byte Magique - Ligne ~234
```cpp
// Sécurité Universelle : On vérifie que le premier octet est 0xE9 (Magic Byte Espressif)
if (Update.progress() == 0 && upload.currentSize > 0) {
    if (upload.buf[0] != 0xE9) {
        Serial.println("[OTA] Error: Not a valid ESP firmware (Magic Byte 0xE9 missing)!");
        return; // On ignore la suite
    }
```

### 2. Portail Web HTML - Lignes ~158-217
**Fonctionnalité complète incluant :**
- Interface responsive avec thème sombre (`#0f172a` à `#38bdf8`)
- Validation extension `.bin` côté client (JavaScript)
- Tracking progress en temps réel via XMLHttpRequest.upload.progress
- Feedback visuel : 0% → "Installation en cours..." → Succès/Échec
- Redirection automatique après réponse HTTP

### 3. Réponse OTA + Redémarrage - Lignes ~256-259
```cpp
void GuardianOTA::_otaFinalize() {
    _server.sendHeader("Connection", "close");
    _server.send(200, "text/plain", Update.hasError() ? "FAIL" : "OK");
    delay(1000);  // Délai pour permettre au client de lire la réponse
    if (!Update.hasError()) ESP.restart();  // Redémarrage automatique sur succès
}
```

### 4. Gestion LED RGB/Monochrome - Lignes ~85-92
**Support dual mode :**
- **RGB (NeoPixel)** : `_pixel.setPixelColor()` + `_pixel.show()`
- **Simple LED** : `digitalWrite(_ledPin, HIGH|LOW)` via conversion couleur

### 5. Blinking LED - Ligne ~94-102
```cpp
void GuardianOTA::_blink(uint32_t color, unsigned long interval) {
    if (now - _lastBlinkTime >= interval) {
        _lastBlinkTime = now;
        _setPixelColor(color);  // Allumage
    } else if (now - _lastBlinkTime >= _flashDuration) {
        _setPixelColor(0);      // Éteindre
    }
}
```

---

## 📊 Résumé des Contrôles de Sécurité

| Contrôle | Position | Description |
|----------|----------|-------------|
| Extension .bin | Portail web (JS) | Restriction côté client avant upload |
| Byte magique 0xE9 | Ligne ~234 | Validation obligatoire du firmware ESP32 |
| Longueur mot de passe AP | `setAccessPointCredentials()` | Minimum 8 caractères requis |

---

*Document généré automatiquement - ESP GuardianOTA v1.0.0*
