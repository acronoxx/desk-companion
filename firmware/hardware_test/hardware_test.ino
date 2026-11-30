// Test du montage : LED + vibreur sur ESP32 DevKit 30 broches (ESP-WROOM-32).
//
// Montage :
//   - LED      : GPIO2 -> LED -> résistance 220 ohms -> GND
//   - Vibreur  : GPIO5 -> (résistance ~1 kohm) -> base du 2N2222
//                collecteur -> vibreur -> 3V3/5V, émetteur -> GND
//                (ajouter une diode de roue libre aux bornes du moteur si possible)
//
// Les deux tests tournent en même temps, sans delay(), grâce à millis().
// Ce dossier est pour l'IDE Arduino : PlatformIO ne le compile pas.

// ---- Broches ----
const uint8_t BROCHE_LED     = 2;  // D2
const uint8_t BROCHE_VIBREUR = 5;  // D5 (via transistor)

// ---- Type de buzzer ----
// true  : buzzer passif (il faut lui envoyer une fréquence avec tone())
// false : buzzer actif ou moteur vibrant (simple niveau haut/bas)
const bool    BUZZER_PASSIF    = true;
const uint32_t FREQUENCE_HZ    = 2000;  // fréquence du son pour un buzzer passif

// ---- Durées en millisecondes ----
const uint32_t LED_ALLUMEE_MS    = 1000;
const uint32_t LED_ETEINTE_MS    = 1000;
const uint32_t VIBREUR_ACTIF_MS  = 500;
const uint32_t VIBREUR_COUPE_MS  = 1000;

// ---- État courant ----
bool ledAllumee     = false;
bool vibreurActif   = false;
uint32_t dernierChangementLed     = 0;
uint32_t dernierChangementVibreur = 0;

void setup() {
  Serial.begin(115200);
  delay(500);  // laisse le moniteur série s'initialiser

  pinMode(BROCHE_LED, OUTPUT);
  pinMode(BROCHE_VIBREUR, OUTPUT);
  digitalWrite(BROCHE_LED, LOW);
  digitalWrite(BROCHE_VIBREUR, LOW);

  Serial.println("Test LED + vibreur demarre");
}

void loop() {
  uint32_t maintenant = millis();

  // --- LED : 1 s allumée, 1 s éteinte ---
  uint32_t dureeLed = ledAllumee ? LED_ALLUMEE_MS : LED_ETEINTE_MS;
  if (maintenant - dernierChangementLed >= dureeLed) {
    dernierChangementLed = maintenant;
    ledAllumee = !ledAllumee;
    digitalWrite(BROCHE_LED, ledAllumee ? HIGH : LOW);
    Serial.println(ledAllumee ? "LED : allumee" : "LED : eteinte");
  }

  // --- Vibreur : 500 ms actif, 1 s coupé ---
  uint32_t dureeVibreur = vibreurActif ? VIBREUR_ACTIF_MS : VIBREUR_COUPE_MS;
  if (maintenant - dernierChangementVibreur >= dureeVibreur) {
    dernierChangementVibreur = maintenant;
    vibreurActif = !vibreurActif;
    if (BUZZER_PASSIF) {
      if (vibreurActif) {
        tone(BROCHE_VIBREUR, FREQUENCE_HZ);
      } else {
        noTone(BROCHE_VIBREUR);
        digitalWrite(BROCHE_VIBREUR, LOW);
      }
    } else {
      digitalWrite(BROCHE_VIBREUR, vibreurActif ? HIGH : LOW);
    }
    Serial.println(vibreurActif ? "Vibreur : actif" : "Vibreur : coupe");
  }
}
