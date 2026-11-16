// ForestGuard - ESP32 + Blynk
// Les identifiants (Wi-Fi, Blynk) sont dans include/secrets.h (non publie sur Git).
#include "secrets.h"      // doit etre AVANT les bibliotheques Blynk
#define BLYNK_PRINT Serial

#include <Arduino.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>

#define PIN_DHT   4
#define PIN_FLAME 5    // KY-026 D0
#define PIN_PIR   18   // HC-SR505 OUT
#define PIN_BUZ   19

const char* WIFI_SSID = WIFI_SSID_VALUE;
const char* WIFI_PASS = WIFI_PASS_VALUE;

const float SEUIL_TEMP = 35.0;
const float SEUIL_HUM  = 30.0;
const unsigned long PIR_CHAUFFE = 30000;
const unsigned long COOLDOWN_NOTIF = 60000;   // 1 notification max par minute

DHT dht(PIN_DHT, DHT11);
BlynkTimer timer;

bool onDht = true, onFlame = true, onPir = true, onBuz = true;
float temp = NAN, hum = NAN;
int flame = 0, pir = 0, cptFlamme = 0;
String niveau = "NORMAL", dernierNiveau = "NORMAL";
bool buzActif = false;
unsigned long derniereNotif = 0;

String calculerNiveau() {
  if (!onDht && !onFlame && !onPir) return "OFF";
  bool f = onFlame && flame == 1;
  bool mouv = onPir && pir == 1;
  bool anormal = onDht && !isnan(temp) && !isnan(hum) && (temp >= SEUIL_TEMP || hum <= SEUIL_HUM);
  if (f && (mouv || anormal)) return "DANGER";
  if (f) return "SUSPECT";
  if (mouv || anormal) return "VIGILANCE";
  return "NORMAL";
}

void lireDht() {
  if (!onDht) return;
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (isnan(t) || isnan(h) || t < 0 || t > 50 || h < 20 || h > 90) { temp = NAN; hum = NAN; }
  else { temp = t; hum = h; }
}

void lireNumeriques() {
  if (onFlame) {                               // KY-026 : LOW = flamme, avec anti-fausses alertes
    if (digitalRead(PIN_FLAME) == LOW) { if (cptFlamme < 10) cptFlamme++; }
    else if (cptFlamme > 0) cptFlamme--;
    flame = (cptFlamme >= 5) ? 1 : 0;
  } else { cptFlamme = 0; flame = 0; }
  pir = (onPir && millis() > PIR_CHAUFFE && digitalRead(PIN_PIR) == HIGH) ? 1 : 0;   // PIR : HIGH = mouvement
  niveau = calculerNiveau();
}

void gererBuzzer() {                           // scenario sonore, sans delay
  bool sonne = false;
  if (onBuz) {
    unsigned long t = millis();
    if (niveau == "DANGER") sonne = true;                 // continu
    else if (flame == 1) sonne = (t % 400) < 200;         // flamme : bips rapides
    else if (pir == 1) { unsigned long p = t % 2000; sonne = (p < 150) || (p >= 300 && p < 450); }  // 2 bips
  }
  buzActif = sonne;
  digitalWrite(PIN_BUZ, sonne ? HIGH : LOW);
}

// ---- Ordres venant de l'app ----
BLYNK_WRITE(V4) { onDht   = param.asInt(); }
BLYNK_WRITE(V5) { onFlame = param.asInt(); }
BLYNK_WRITE(V6) { onPir   = param.asInt(); }
BLYNK_WRITE(V7) { onBuz   = param.asInt(); }

BLYNK_CONNECTED() {
  Blynk.syncVirtual(V4, V5, V6, V7);           // recupere l'etat des interrupteurs
  Serial.println("Blynk connecte");
}

// ---- Envoi vers l'app (toutes les 2 s) ----
void envoyerBlynk() {
  lireDht();
  if (Blynk.connected()) {
    if (!isnan(temp)) Blynk.virtualWrite(V0, temp);
    if (!isnan(hum))  Blynk.virtualWrite(V1, hum);
    Blynk.virtualWrite(V2, flame);
    Blynk.virtualWrite(V3, pir);
    Blynk.virtualWrite(V8, niveau);
    Blynk.virtualWrite(V9, buzActif ? 1 : 0);

    if (niveau != dernierNiveau) {             // notification au changement de niveau
      if ((niveau == "SUSPECT" || niveau == "DANGER") && millis() - derniereNotif > COOLDOWN_NOTIF) {
        derniereNotif = millis();
        if (niveau == "DANGER") Blynk.logEvent("danger", "Flamme + mouvement ou chaleur : zone 1");
        else Blynk.logEvent("suspect", "Flamme detectee : zone 1");
      }
      dernierNiveau = niveau;
    }
  }
  Serial.printf("T=%.1f H=%.1f F=%d PIR=%d LEVEL=%s\n", temp, hum, flame, pir, niveau.c_str());
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  dht.begin();
  pinMode(PIN_FLAME, INPUT);
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_BUZ, OUTPUT);
  digitalWrite(PIN_BUZ, LOW);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Blynk.config(BLYNK_AUTH_TOKEN);              // ne bloque pas : la carte marche meme sans Internet
  timer.setInterval(2000L, envoyerBlynk);
  Serial.println("PIR en chauffe: ignore pendant 30 s");
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) Blynk.run();
  timer.run();
  static unsigned long tCap = 0;
  if (millis() - tCap >= 100) { tCap = millis(); lireNumeriques(); }
  gererBuzzer();
}
