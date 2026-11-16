# ForestGuard

Système de détection précoce d'incendie de forêt basé sur un ESP32, avec supervision sur l'app mobile Blynk.

## Matériel

| Composant | Rôle | Pin ESP32 | Alimentation |
|---|---|---|---|
| DHT11 | Température et humidité | GPIO 4 | 3V3 |
| KY-026 | Détection de flamme (D0) | GPIO 5 | 3V3 |
| PIR HC-SR505 | Détection de mouvement | GPIO 18 | 5V (VIN) |
| Buzzer actif | Alarme sonore | GPIO 19 | GPIO |

Tous les GND sont reliés ensemble. Si le DHT11 est un composant nu à 4 pattes, ajouter une résistance de 10 kΩ entre DATA et 3V3.

## Niveaux d'alerte et scénario du buzzer

| Situation | Niveau | Buzzer |
|---|---|---|
| Rien | NORMAL | Silencieux |
| Mouvement seul, ou chaleur / air sec | VIGILANCE | 2 bips courts (mouvement) |
| Flamme seule | SUSPECT | Bips rapides |
| Flamme + mouvement ou chaleur | DANGER | Son continu |

Seuils par défaut : température ≥ 35 °C, humidité ≤ 30 %.

## Installation

1. Installer [PlatformIO](https://platformio.org/) (extension VS Code).
2. Cloner ce dépôt et l'ouvrir dans VS Code.
3. Copier `include/secrets.example.h` en `include/secrets.h` et remplir :
   - le nom et le mot de passe du Wi-Fi (2,4 GHz uniquement)
   - `BLYNK_TEMPLATE_ID`, `BLYNK_TEMPLATE_NAME`, `BLYNK_AUTH_TOKEN` (blynk.cloud, appareil, Device Info)
4. Téléverser (Upload), puis ouvrir le moniteur série (115200).

## Configuration Blynk

Créer ces datastreams (Virtual Pins) dans le template :

| Pin | Nom | Type | Min-Max | Widget |
|---|---|---|---|---|
| V0 | Temperature | Double | 0-50 | Gauge |
| V1 | Humidite | Double | 0-100 | Gauge |
| V2 | Flamme | Integer | 0-1 | LED |
| V3 | Mouvement | Integer | 0-1 | LED |
| V4 | SW DHT11 | Integer | 0-1 | Switch |
| V5 | SW Flamme | Integer | 0-1 | Switch |
| V6 | SW PIR | Integer | 0-1 | Switch |
| V7 | SW Buzzer | Integer | 0-1 | Switch |
| V8 | Niveau | String | | Label |
| V9 | Buzzer actif | Integer | 0-1 | LED |

Créer aussi deux événements nommés exactement `suspect` et `danger` avec notification push.

## Sécurité

Ne jamais publier `include/secrets.h` : il est exclu par `.gitignore`. Si un mot de passe ou un token a été publié par erreur, le changer immédiatement.

## Feuille de route

- Lien LoRa entre l'émetteur et la passerelle
- Publication MQTT sur HiveMQ Cloud
- Node-RED et alertes Telegram
