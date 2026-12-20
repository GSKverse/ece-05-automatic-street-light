/*
 * Automatic Street Light Controller (LDR + Relay, with Hysteresis)
 * ----------------------------------------------------------------
 * An LDR voltage divider measures ambient light. A moving average
 * removes flicker, two thresholds (hysteresis) stop relay chatter at
 * dusk, and a minimum on/off hold time protects the lamp and relay.
 * Thresholds can be tuned at runtime over serial:  "ON 300", "OFF 450".
 * Author: Gudipudi Sravan Kumar | MIT License
 */
#include <EEPROM.h>

const uint8_t PIN_LDR = A0, PIN_RELAY = 7, PIN_LED = 13;
const unsigned long MIN_HOLD_MS = 10000;   // never switch faster than this
const uint8_t N_AVG = 16;

int thrOn = 300;     // ADC below this -> dark -> lamp ON
int thrOff = 450;    // ADC above this -> bright -> lamp OFF
int samples[N_AVG];
uint8_t idx = 0;
long sum = 0;
bool lampOn = false;
unsigned long lastSwitch = 0;

void loadThresholds() {
  int a, b;
  EEPROM.get(0, a);
  EEPROM.get(2, b);
  if (a > 0 && a < b && b < 1024) { thrOn = a; thrOff = b; }
}

void saveThresholds() {
  EEPROM.put(0, thrOn);
  EEPROM.put(2, thrOff);
}

void handleSerial() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  cmd.toUpperCase();
  if (cmd.startsWith("ON "))  thrOn = cmd.substring(3).toInt();
  if (cmd.startsWith("OFF ")) thrOff = cmd.substring(4).toInt();
  if (thrOn >= thrOff) thrOff = thrOn + 50;         // keep a hysteresis band
  saveThresholds();
  Serial.print(F("# thresholds on/off = "));
  Serial.print(thrOn); Serial.print('/'); Serial.println(thrOff);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_RELAY, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  loadThresholds();
  for (uint8_t i = 0; i < N_AVG; i++) { samples[i] = analogRead(PIN_LDR); sum += samples[i]; }
  Serial.println(F("time_ms,light_adc,lamp"));
}

void loop() {
  static unsigned long lastSample = 0, lastLog = 0;
  handleSerial();
  if (millis() - lastSample < 50) return;
  lastSample = millis();

  sum -= samples[idx];
  samples[idx] = analogRead(PIN_LDR);
  sum += samples[idx];
  idx = (idx + 1) % N_AVG;
  int light = sum / N_AVG;

  bool want = lampOn;
  if (!lampOn && light < thrOn) want = true;
  if (lampOn && light > thrOff) want = false;
  if (want != lampOn && millis() - lastSwitch > MIN_HOLD_MS) {
    lampOn = want;
    lastSwitch = millis();
    digitalWrite(PIN_RELAY, lampOn);
    digitalWrite(PIN_LED, lampOn);
  }
  if (millis() - lastLog >= 1000) {
    lastLog = millis();
    Serial.print(millis()); Serial.print(',');
    Serial.print(light); Serial.print(',');
    Serial.println(lampOn);
  }
}
