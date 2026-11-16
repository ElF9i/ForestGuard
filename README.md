# ForestGuard

Système de détection précoce d'incendie de forêt basé sur un **ESP32**. Il surveille la température, l'humidité, les flammes et les mouvements, déclenche une alarme sonore selon un scénario, et envoie les mesures et les notifications sur l'application mobile **Blynk**.

## Fonctionnalités

- Mesure de la température et de l'humidité (DHT11)
- Détection de flamme (KY-026) avec filtre anti-fausses alertes
- Détection de mouvement (PIR HC-SR505)
- Quatre niveaux d'alerte : NORMAL, VIGILANCE, SUSPECT, DANGER
- Buzzer avec un rythme différent par niveau
- Application mobile Blynk : jauges, voyants, interrupteurs par capteur
- Notifications push aux niveaux SUSPECT et DANGER (une par minute au maximum)
- Les capteurs et le buzzer continuent de fonctionner sans Internet

## Matériel

| Composant | Rôle | Pin ESP32 | Alimentation |
|---|---|---|---|
| DHT11 | Température et humidité | GPIO 4 | 3V3 |
| KY-026 | Détection de flamme (sortie D0) | GPIO 5 | 3V3 |
| PIR HC-SR505 | Détection de mouvement | GPIO 18 | 5V (VIN) |
| Buzzer actif | Alarme sonore | GPIO 19 | GPIO |

- Tous les GND sont reliés ensemble.
- Si le DHT11 est un composant nu à 4 pattes, ajouter une résistance de 10 kΩ entre DATA et 3V3.
- Le PIR ne fonctionne pas sur 3V3 : l'alimenter en 5V. Sa sortie (environ 3,3 V) se branche directement sur le GPIO.
- Éviter les GPIO 0, 2, 12, 15 (démarrage) et 6 à 11 (mémoire flash).

## Niveaux d'alerte et scénario du buzzer

| Situation | Niveau | Buzzer |
|---|---|---|
| Rien | NORMAL | Silencieux |
| Mouvement seul, ou chaleur / air sec | VIGILANCE | 2 bips courts (mouvement) |
| Flamme seule | SUSPECT | Bips rapides |
| Flamme + mouvement ou chaleur | DANGER | Son continu |

Seuils par défaut : température ≥ 35 °C, humidité ≤ 30 % (modifiables dans `src/main.cpp`).
Le PIR est ignoré pendant les 30 premières secondes (temps de chauffe).

## Structure du projet

```
ForestGuard/
├── platformio.ini
├── src/
│   └── main.cpp
└── include/
    ├── secrets.example.h   (modèle, publié)
    └── secrets.h           (vos identifiants, jamais publié)
```

## Installation

1. Installer [PlatformIO](https://platformio.org/) (extension VS Code).
2. Cloner ce dépôt et l'ouvrir dans VS Code.
3. Copier `include/secrets.example.h` en `include/secrets.h`, puis remplir :
   - le nom et le mot de passe du Wi-Fi (2,4 GHz uniquement, l'ESP32 ne gère pas le 5 GHz)
   - `BLYNK_TEMPLATE_ID`, `BLYNK_TEMPLATE_NAME`, `BLYNK_AUTH_TOKEN` (blynk.cloud, appareil, Device Info)
4. Brancher la carte, cliquer sur **Upload**, puis ouvrir le moniteur série (115200).
5. Si le téléversement ne démarre pas, maintenir le bouton **BOOT** pendant que PlatformIO affiche « Connecting… ».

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

Créer aussi deux événements nommés exactement `suspect` et `danger`, avec notification push.

## Dépannage

| Problème | Piste |
|---|---|
| Valeurs absurdes du DHT (par exemple 332.9) | Le type dans le code ne correspond pas au capteur : `DHT11` ou `DHT22` |
| `T=nan H=nan` | Vérifier le fil DATA (GPIO 4), l'alimentation 3V3 et la résistance 10 kΩ |
| `F=1` en permanence | Baisser la sensibilité du KY-026 (potentiomètre bleu), l'éloigner des lampes et du soleil |
| Rien dans l'app Blynk | Vérifier le Wi-Fi, le token, le Template ID, et chercher `Blynk connecte` dans le moniteur |
| `Invalid auth token` | Le token ne correspond pas à l'appareil |
| Pas de notification | Les événements doivent s'appeler exactement `suspect` et `danger` |

## Sécurité

Ne jamais publier `include/secrets.h` : il est exclu par `.gitignore`. Si un mot de passe ou un token a été publié par erreur, le changer immédiatement.

## Feuille de route

- Lien LoRa entre l'émetteur et la passerelle
- Publication MQTT sur HiveMQ Cloud
- Node-RED et alertes Telegram
