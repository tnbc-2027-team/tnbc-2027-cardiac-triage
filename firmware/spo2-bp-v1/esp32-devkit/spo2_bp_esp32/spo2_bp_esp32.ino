/*
 * spo2_bp_esp32.ino
 * TMU BioDesign Team - VITALINK: SpO2 + blood pressure on one ESP32 DevKit
 *
 * SpO2: MAX30102 board on I2C. Same pins, settings and algorithm as ecg-spo2-v1.
 *         SDA -> GPIO21, SCL -> GPIO22, VIN -> 3V3, GND -> GND
 * BP:   BIOS monitor, listening to its UART at 9600 baud.
 *         BIOS Tx -> 1k resistor -> GPIO27, BIOS GND -> GND
 *
 * Board:   "ESP32 Dev Module"
 * Library: "SparkFun MAX3010x Pulse and Proximity Sensor Library"
 * Serial Monitor: 115200 baud. Prints one status line per second.
 *
 * Put the SpO2 clip on the hand WITHOUT the cuff: the cuff stops the pulse
 * in its own arm while it is inflated.
 *
 * ECG is left out for now. It can be added without changing these pins.
 */

#include <Wire.h>
#include "MAX30105.h"
#include "spo2_algorithm.h"

// ---------------- Configuration ----------------
static const int PIN_SDA = 21;
static const int PIN_SCL = 22;
static const int BIOS_TX_PIN = 27;

static const byte LED_BRIGHTNESS = 60;
static const byte SAMPLE_AVERAGE = 4;
static const byte LED_MODE       = 2;
static const int  SAMPLE_RATE    = 400;   // averaged by 4 = 100 Hz
static const int  PULSE_WIDTH    = 411;
static const int  ADC_RANGE      = 16384;
static const uint32_t FINGER_IR_THRESHOLD = 50000;
static const uint8_t  MAX3010X_PART_ID    = 0x15;

static const int ALGO_DECIMATION = 4;     // 25 Hz into the algorithm
static const int ALGO_WINDOW     = 100;   // 4 s
static const int ALGO_STEP       = 25;    // update every 1 s

static const uint32_t STATUS_EVERY_MS = 1000;
static const uint32_t BP_IDLE_MS      = 5000;  // no BP message for this long = reading over

// ---------------- Vitals (use these for the screen and triage) ----------------
struct Vitals {
  bool clipOk = false, fingerOn = false;
  int spo2 = 0, hr = 0;                   // 0 = not valid
  bool measuringBp = false;
  int cuff = 0;                           // live cuff pressure, mmHg
  bool haveBp = false, lastBpFailed = false;
  int sys = 0, dia = 0, bpPulse = 0;
  uint32_t bpAt = 0;                      // millis() of the last good result
} v;

// ---------------- SpO2 ----------------
MAX30105 sensor;
uint32_t lastSensorCheck = 0;
uint32_t irWin[ALGO_WINDOW], redWin[ALGO_WINDOW];
int winCount = 0, newSinceCalc = 0, sumCount = 0;
uint32_t irSum = 0, redSum = 0;

void resetSpo2() {
  winCount = newSinceCalc = sumCount = 0;
  irSum = redSum = 0;
  v.spo2 = v.hr = 0;
}

void handlePpgSample(uint32_t red, uint32_t ir) {
  v.fingerOn = ir >= FINGER_IR_THRESHOLD;
  if (!v.fingerOn) { resetSpo2(); return; }

  irSum += ir;
  redSum += red;
  if (++sumCount < ALGO_DECIMATION) return;
  if (winCount == ALGO_WINDOW) {
    memmove(irWin, irWin + 1, (ALGO_WINDOW - 1) * sizeof(uint32_t));
    memmove(redWin, redWin + 1, (ALGO_WINDOW - 1) * sizeof(uint32_t));
    winCount--;
  }
  irWin[winCount] = irSum / ALGO_DECIMATION;
  redWin[winCount] = redSum / ALGO_DECIMATION;
  winCount++;
  irSum = redSum = 0;
  sumCount = 0;

  if (winCount == ALGO_WINDOW && ++newSinceCalc >= ALGO_STEP) {
    newSinceCalc = 0;
    int32_t spo2, hr;
    int8_t spo2Valid, hrValid;
    maxim_heart_rate_and_oxygen_saturation(irWin, ALGO_WINDOW, redWin,
                                           &spo2, &spo2Valid, &hr, &hrValid);
    v.spo2 = (spo2Valid && spo2 >= 50 && spo2 <= 100) ? spo2 : 0;
    v.hr   = (hrValid && hr >= 30 && hr <= 220) ? hr : 0;
  }
}

bool trySensor() {
  if (!sensor.begin(Wire, I2C_SPEED_FAST)) return false;
  sensor.setup(LED_BRIGHTNESS, SAMPLE_AVERAGE, LED_MODE,
               SAMPLE_RATE, PULSE_WIDTH, ADC_RANGE);
  sensor.clearFIFO();
  resetSpo2();
  v.clipOk = true;
  Serial.println("# SpO2 sensor connected");
  return true;
}

void updateSpo2(uint32_t now) {
  if (now - lastSensorCheck >= (v.clipOk ? 1000u : 2000u)) {
    lastSensorCheck = now;
    if (!v.clipOk) {
      trySensor();
    } else if (sensor.readPartID() != MAX3010X_PART_ID) {
      v.clipOk = v.fingerOn = false;
      resetSpo2();
      Serial.println("# SpO2 sensor disconnected");
    }
  }
  if (!v.clipOk) return;
  sensor.check();
  while (sensor.available()) {
    uint32_t red = sensor.getFIFORed();
    uint32_t ir  = sensor.getFIFOIR();
    sensor.nextSample();
    handlePpgSample(red, ir);
  }
}

// ---------------- BP (BIOS UART) ----------------
// FD FD FB hi lo 0D 0A          live cuff pressure
// FD FD FC sys dia pulse 0D 0A  final result, sent 3 times
uint8_t msg[16];
int msgLen = 0;
uint32_t lastPressureAt = 0;

void printUnknown() {
  Serial.print("# Unknown BIOS message:");
  for (int i = 0; i < msgLen; i++) Serial.printf(" %02X", msg[i]);
  Serial.println();
}

void handleBpMessage(uint32_t now) {
  if (msg[2] == 0xFB && msgLen == 7) {
    if (!v.measuringBp) {
      Serial.println("# BP reading started");
      v.haveBp = false;                   // never show an old BP as the new one
      v.lastBpFailed = false;
    }
    v.measuringBp = true;
    v.cuff = msg[3] * 256 + msg[4];
    lastPressureAt = now;
  } else if (msg[2] == 0xFC && msgLen == 8 && msg[4] > 0 && msg[3] > msg[4]) {
    bool repeat = v.haveBp && !v.measuringBp && now - v.bpAt < 2000;
    v.sys = msg[3];
    v.dia = msg[4];
    v.bpPulse = msg[5];
    v.bpAt = now;
    v.haveBp = true;
    v.measuringBp = v.lastBpFailed = false;
    if (!repeat)
      Serial.printf("# BP RESULT %d/%d mmHg, pulse %d\n", v.sys, v.dia, v.bpPulse);
  } else {
    printUnknown();
  }
}

void addBpByte(uint8_t b, uint32_t now) {
  if (msgLen < 2) {
    if (b == 0xFD) msg[msgLen++] = b;
    else msgLen = 0;
    return;
  }
  msg[msgLen++] = b;
  int full = msg[2] == 0xFB ? 7 : msg[2] == 0xFC ? 8 : 0;
  bool ended = msg[msgLen - 2] == 0x0D && msg[msgLen - 1] == 0x0A;
  if (full) {
    if (msgLen < full) return;
    if (ended) handleBpMessage(now);
    msgLen = 0;
  } else if ((ended && msgLen >= 5) || msgLen == (int)sizeof(msg)) {
    handleBpMessage(now);
    msgLen = 0;
  }
}

void updateBp(uint32_t now) {
  while (Serial1.available()) addBpByte(Serial1.read(), now);
  if (v.measuringBp && now - lastPressureAt > BP_IDLE_MS) {
    v.measuringBp = false;
    v.lastBpFailed = true;
    Serial.println("# BP reading ended without a result");
  }
}

// ---------------- Status line ----------------
void printStatus(uint32_t now) {
  if (!v.clipOk)          Serial.print("SpO2: clip not connected");
  else if (!v.fingerOn)   Serial.print("SpO2: no finger");
  else if (v.spo2 == 0)   Serial.print("SpO2: measuring...");
  else                    Serial.printf("SpO2: %d%%", v.spo2);
  if (v.hr > 0)           Serial.printf("  HR: %d", v.hr);

  Serial.print("  |  BP: ");
  if (v.measuringBp)       Serial.printf("measuring, cuff %d mmHg\n", v.cuff);
  else if (v.lastBpFailed) Serial.println("FAILED, try again");
  else if (v.haveBp)       Serial.printf("%d/%d  pulse %d  (%lu s ago)\n", v.sys, v.dia,
                                         v.bpPulse, (unsigned long)((now - v.bpAt) / 1000));
  else                     Serial.println("no reading yet");
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("# VITALINK SpO2 + BP");
  Serial1.begin(9600, SERIAL_8N1, BIOS_TX_PIN, -1);  // listen only
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setTimeOut(20);
  if (!trySensor()) Serial.println("# SpO2 sensor not found, retrying every 2 s");
  lastSensorCheck = millis();
}

void loop() {
  static uint32_t lastStatus = 0;
  uint32_t now = millis();
  updateSpo2(now);
  updateBp(now);
  if (now - lastStatus >= STATUS_EVERY_MS) {
    lastStatus = now;
    printStatus(now);
  }
  delay(1);
}
