// Hoofdtracker voor de VR-bril (RP2040-Zero + BNO085)
// Stuurt de stand van je hoofd via USB naar Chrome (Web Serial).
//
// SIMULATIE 1 = Wokwi: geen sensor, je draait het hoofd met twee draaiknoppen.
// SIMULATIE 0 = echte bril met BNO085 op GP4 (SDA) en GP5 (SCL).
#define SIMULATIE 1

// ---- Pinnen ----
const int PIN_SDA   = 4;   // BNO085 SDA
const int PIN_SCL   = 5;   // BNO085 SCL
const int PIN_KNOP  = 6;   // recenter-knop, andere kant naar GND
const int PIN_DRAAI = 26;  // alleen simulatie: draaiknop links/rechts (yaw)
const int PIN_KNIK  = 27;  // alleen simulatie: draaiknop op/neer (pitch)

const unsigned long STUUR_ELKE_MS = 10;  // 100 keer per seconde

// Uitvoer, één regel per keer, 115200 baud:
//   Q,w,x,y,z,yaw,pitch,roll   kwaternion + hoeken in graden (na recenter)
//   R                          er is opnieuw gecentreerd
//   I,tekst                    info bij het opstarten
// Invoer: stuur "r" om te recenteren zonder knop.

#if !SIMULATIE
#include <Wire.h>
#include <Adafruit_BNO08x.h>
Adafruit_BNO08x bno(-1);
sh2_SensorValue_t meting;
#endif

struct Quat { float w, x, y, z; };

Quat ruw = {1, 0, 0, 0};       // wat de sensor meet
float refYaw = 0;              // "recht vooruit" in radialen
bool  vraagRecenter = false;

// ---------- wiskunde ----------
Quat maal(const Quat& a, const Quat& b) {
  return { a.w*b.w - a.x*b.x - a.y*b.y - a.z*b.z,
           a.w*b.x + a.x*b.w + a.y*b.z - a.z*b.y,
           a.w*b.y - a.x*b.z + a.y*b.w + a.z*b.x,
           a.w*b.z + a.x*b.y - a.y*b.x + a.z*b.w };
}
float yawVan(const Quat& q)   { return atan2f(2*(q.w*q.z + q.x*q.y), 1 - 2*(q.y*q.y + q.z*q.z)); }
float pitchVan(const Quat& q) { float s = 2*(q.w*q.y - q.z*q.x); s = constrain(s, -1.0f, 1.0f); return asinf(s); }
float rollVan(const Quat& q)  { return atan2f(2*(q.w*q.x + q.y*q.z), 1 - 2*(q.x*q.x + q.y*q.y)); }

// yaw (om Z, omhoog), pitch (om Y), roll (om X), in radialen
Quat uitHoeken(float yaw, float pitch, float roll) {
  float cy = cosf(yaw/2),  sy = sinf(yaw/2);
  float cp = cosf(pitch/2), sp = sinf(pitch/2);
  float cr = cosf(roll/2), sr = sinf(roll/2);
  return { cr*cp*cy + sr*sp*sy, sr*cp*cy - cr*sp*sy, cr*sp*cy + sr*cp*sy, cr*cp*sy - sr*sp*cy };
}

// Recenter draait alleen links/rechts terug; op/neer en scheef blijven echt,
// zodat de horizon niet verschuift.
Quat gecentreerd(const Quat& q) {
  Quat terug = { cosf(-refYaw/2), 0, 0, sinf(-refYaw/2) };
  return maal(terug, q);
}

// ---------- uitvoer ----------
void schrijf(const String& s) {
  Serial.println(s);
#if SIMULATIE
  Serial1.println(s);   // Wokwi toont Serial1 (GP0/GP1) in de Serial Monitor
#endif
}

void stuurStand() {
  Quat q = gecentreerd(ruw);
  const float G = 57.29578f;
  char buf[96];
  snprintf(buf, sizeof buf, "Q,%.4f,%.4f,%.4f,%.4f,%.1f,%.1f,%.1f",
           q.w, q.x, q.y, q.z, yawVan(q)*G, pitchVan(q)*G, rollVan(q)*G);
  schrijf(buf);
}

// ---------- knop ----------
void leesKnop() {
  static bool vorige = HIGH;
  static unsigned long sinds = 0;
  bool nu = digitalRead(PIN_KNOP);
  if (nu != vorige && millis() - sinds > 30) {   // 30 ms tegen dender
    sinds = millis();
    vorige = nu;
    if (nu == LOW) vraagRecenter = true;           // ingedrukt (pull-up -> LOW)
  }
}

void leesCommando(Stream& s) {
  while (s.available()) {
    char c = s.read();
    if (c == 'r' || c == 'R') vraagRecenter = true;
  }
}

// ---------- sensor ----------
#if SIMULATIE
void leesSensor() {
  // draaiknoppen: links/rechts -180..180 graden, op/neer -60..60 graden
  float yaw   = (analogRead(PIN_DRAAI) / 1023.0f * 360.0f - 180.0f) / 57.29578f;
  float pitch = (analogRead(PIN_KNIK)  / 1023.0f * 120.0f -  60.0f) / 57.29578f;
  float roll  = 3.0f / 57.29578f * sinf(millis() / 1000.0f);  // klein wiebelen
  ruw = uitHoeken(yaw, pitch, roll);
}
#else
void zetRapportAan() {
  if (!bno.enableReport(SH2_GAME_ROTATION_VECTOR, 10000))  // 100 Hz, zonder kompas
    schrijf("I,kon rapport niet aanzetten");
}
void leesSensor() {
  if (bno.wasReset()) zetRapportAan();
  while (bno.getSensorEvent(&meting)) {
    if (meting.sensorId == SH2_GAME_ROTATION_VECTOR) {
      ruw = { meting.un.gameRotationVector.real, meting.un.gameRotationVector.i,
              meting.un.gameRotationVector.j,    meting.un.gameRotationVector.k };
    }
  }
}
#endif

void setup() {
  Serial.begin(115200);
#if SIMULATIE
  Serial1.begin(115200);
#endif
  pinMode(PIN_KNOP, INPUT_PULLUP);   // interne pull-up, geen weerstand nodig
  delay(500);

#if SIMULATIE
  schrijf("I,SIMULATIE: draai aan de knoppen, druk op de knop om te recenteren");
#else
  Wire.setSDA(PIN_SDA);
  Wire.setSCL(PIN_SCL);
  Wire.begin();
  // BNO085-bordjes gebruiken adres 0x4A of 0x4B
  if (bno.begin_I2C(0x4A, &Wire) || bno.begin_I2C(0x4B, &Wire)) {
    schrijf("I,BNO085 gevonden");
  } else {
    while (true) { schrijf("I,BNO085 NIET gevonden: kijk de draadjes na"); delay(1000); }
  }
  zetRapportAan();
#endif
}

void loop() {
  leesSensor();
  leesKnop();
  leesCommando(Serial);
#if SIMULATIE
  leesCommando(Serial1);
#endif

  if (vraagRecenter) {
    vraagRecenter = false;
    refYaw = yawVan(ruw);
    schrijf("R");
  }

  static unsigned long laatst = 0;
  if (millis() - laatst >= STUUR_ELKE_MS) {
    laatst = millis();
    stuurStand();
  }
}
