#include <LiquidCrystal.h>
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

// ---- pins ----
const int SENSE_PIN  = A0;
const int RESET_PIN  = A1;  // button
const int LED1_PIN   = 8;   // stage 1 load
const int LED2_PIN   = 9;   // stage 1 load
const int RELAY_PIN  = 7;   // stage 2 load (fan)
const int ALARM_LED  = 10;  // red LED
const int BUZZER_PIN = 6;

// ---- measurement ----
const float DIVIDER    = 3.0;
const float VREF       = 5.0;
const float DIODE_DROP = 0.7;
const float NO_BATT_V  = 5.3;  // below this = supply lost

// ---- protection settings (9V battery) ----
const float STAGE1_TRIP    = 7.5;
const float STAGE1_RESTORE = 7.7;  // min V to allow reset
const float STAGE2_TRIP    = 7.0;
const float STAGE2_RESTORE = 7.2;
const unsigned long TRIP_DELAY = 3000;

// ---- logging ----
const int LOG_EVERY = 10;  // seconds between log lines

bool stage1Shed = false;
bool stage2Shed = false;
unsigned long low1Start = 0;
unsigned long low2Start = 0;
unsigned long lastUpdate = 0;
int logCount = 0;
int lastStage = -1;

// ---- SoC table ----
const float V_TABLE[]   = {6.0, 6.6, 7.2, 7.8, 8.4, 9.0, 9.6};
const int   SOC_TABLE[] = {  0,  10,  20,  40,  60,  80, 100};
const int   N = 7;

float readBattery() {
  long sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogRead(SENSE_PIN);
    delay(2);
  }
  float vin = (sum / 16.0) * VREF / 1023.0 * DIVIDER;
  return vin + DIODE_DROP;
}

int socFromVoltage(float v) {
  if (v <= V_TABLE[0])     return 0;
  if (v >= V_TABLE[N - 1]) return 100;
  for (int i = 0; i < N - 1; i++) {
    if (v < V_TABLE[i + 1]) {
      float f = (v - V_TABLE[i]) / (V_TABLE[i + 1] - V_TABLE[i]);
      return SOC_TABLE[i] + f * (SOC_TABLE[i + 1] - SOC_TABLE[i]);
    }
  }
  return 100;
}

void beep(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(BUZZER_PIN, HIGH); delay(150);
    digitalWrite(BUZZER_PIN, LOW);  delay(150);
  }
}

// trips only - no auto restore (lockout)
bool checkTrip(float v, float trip, bool &shed, unsigned long &lowStart) {
  if (shed) return false;
  if (v < trip) {
    if (lowStart == 0) lowStart = millis();
    if (millis() - lowStart >= TRIP_DELAY) {
      shed = true;
      return true;   // new trip
    }
  } else {
    lowStart = 0;
  }
  return false;
}

// operator reset: only allowed if voltage has recovered
void handleReset(float v) {
  if (!stage1Shed && !stage2Shed) return;
  if (v > STAGE1_RESTORE) {          // clear everything
    stage1Shed = false;
    stage2Shed = false;
    low1Start = 0;
    low2Start = 0;
    beep(1);
  } else if (stage2Shed && v > STAGE2_RESTORE) {
    stage2Shed = false;              // fan back, LEDs stay off
    low2Start = 0;
    beep(1);
  } else {                           // refused: voltage too low
    digitalWrite(BUZZER_PIN, HIGH);
    delay(600);
    digitalWrite(BUZZER_PIN, LOW);
  }
  while (digitalRead(RESET_PIN) == LOW) delay(10); // wait for release
}

void logLine(float vbat, int stage) {
  Serial.print(millis() / 1000); Serial.print(",");
  Serial.print(vbat, 2);         Serial.print(",");
  Serial.print(socFromVoltage(vbat)); Serial.print(",");
  Serial.println(stage);
}

void setup() {
  Serial.begin(9600);
  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(ALARM_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RESET_PIN, INPUT_PULLUP);
  lcd.begin(16, 2);
  lcd.print("Battery Monitor");
  delay(1500);
  lcd.clear();
  Serial.println("time_s,vbat,soc,stage");
}

void loop() {
  float vbat  = readBattery();
  bool noBatt = vbat < NO_BATT_V;

  if (!noBatt) {
    if (checkTrip(vbat, STAGE1_TRIP, stage1Shed, low1Start)) beep(2);
    if (checkTrip(vbat, STAGE2_TRIP, stage2Shed, low2Start)) beep(3);
  } else {
    // supply lost or collapsed: trip everything + lock out
    if (!stage2Shed) beep(3);
    stage1Shed = true;
    stage2Shed = true;
  }
  if (stage2Shed) stage1Shed = true;  // stage 2 includes stage 1

  if (digitalRead(RESET_PIN) == LOW) handleReset(vbat);

  // outputs
  digitalWrite(LED1_PIN,  !stage1Shed ? HIGH : LOW);
  digitalWrite(LED2_PIN,  !stage1Shed ? HIGH : LOW);
  digitalWrite(RELAY_PIN, !stage2Shed ? HIGH : LOW);
  digitalWrite(ALARM_LED, (stage1Shed || stage2Shed) ? HIGH : LOW);

  int stage = stage2Shed ? 2 : (stage1Shed ? 1 : 0);

  // log instantly when the stage changes (exact trip times)
  if (stage != lastStage) {
    logLine(vbat, stage);
    lastStage = stage;
    logCount = 0;
  }

  // once per second: re-sync + redraw screen, log every LOG_EVERY s
  if (millis() - lastUpdate >= 1000) {
    lastUpdate = millis();

    lcd.begin(16, 2);  // re-sync every second (fan noise)

    lcd.setCursor(0, 0);
    if (noBatt) {
      lcd.print("NO BATTERY      ");
    } else {
      lcd.print("V:");
      lcd.print(vbat, 2);
      lcd.print(" SoC:");
      lcd.print(socFromVoltage(vbat));
      lcd.print("%   ");
    }

    lcd.setCursor(0, 1);
    if (noBatt)          lcd.print("CHECK SUPPLY    ");
    else if (stage == 0) lcd.print("STATUS: NORMAL  ");
    else if (stage == 1) lcd.print("SHED 1 - LOCKOUT");
    else                 lcd.print("SHED 2 - LOCKOUT");

    if (++logCount >= LOG_EVERY) {
      logCount = 0;
      logLine(vbat, stage);
    }
  }

  delay(50);
}