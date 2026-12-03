/*
 * ecg_spo2_v1_esp32.ino  -  firmware v1.1
 * TMU BioDesign Team - Portable Cardiac Triage System
 *
 * Combined ECG + SpO2 prototype: both sensors on one breadboard, one ESP32.
 *   ECG:  AD8232 board (hardware/ecg-schematic-v1, Rev A)
 *   SpO2: MAX30102 board (I2C), e.g. the MAXREFDES117# in the finger clip
 * Wiring: see ../PINOUT.md
 *
 * Board:   Tools > Board > esp32 > "ESP32 Dev Module"
 * Library: "SparkFun MAX3010x Pulse and Proximity Sensor Library" (Library Manager)
 *
 * ---------------------------------------------------------------------------
 * OUTPUT (115200 baud) - one CSV line per ECG sample, 250 lines per second:
 *
 *   ms,ECG,RED,IR,O2SAT,BPM,STATUS
 *   1234,2051,98123,104550,98,72,0
 *
 *   ms      sample time from the ECG sample count (4 ms steps), restarts at 0 on reset
 *   ECG     raw ECG reading (0-4095). 0 when an electrode is off.
 *   RED,IR  latest raw MAX30102 readings (100 Hz, so values repeat 2-3 times). 0 if the clip is missing.
 *   O2SAT   SpO2 in % from the on-board algorithm, updated every second from the last 4 s. 0 = not valid.
 *   BPM     heart rate from the finger pulse, same timing. 0 = not valid.
 *   STATUS  0 = all good. Otherwise add up the problems:
 *             1 = ECG electrode off
 *             2 = no finger on the SpO2 sensor
 *             4 = SpO2 sensor (clip) not connected
 *
 * Lines starting with "#" are messages (startup banner, clip connected/disconnected).
 * Programs reading the stream should skip them. The header line is repeated every
 * 10 s so a program that connects late still sees it.
 *
 * The column names O2SAT and BPM are chosen on purpose: Leo treats columns named
 * "SpO2"/"HR" as a table of finished vitals, but this file is a raw recording that
 * Leo should analyse itself. Keep these names if you add columns.
 *
 * RULE FOR LATER CHANGES: don't change or remove these columns. Add new ones at the
 * end (e.g. ECG_FILT for a filtered ECG), so the live plotter, Leo and old
 * recordings keep working.
 *
 * ---------------------------------------------------------------------------
 * ROBUSTNESS
 *   - Starts and streams ECG even if the SpO2 clip is unplugged (STATUS has 4).
 *   - Notices when the clip is unplugged or plugged back in, and reconnects by itself.
 *   - Watchdog: if the program ever freezes for 5 s, the ESP32 restarts itself.
 *   - If the ECG sampling task ever stops, the ESP32 restarts itself.
 *
 * Timing: the ECG is sampled at a fixed 250 Hz by its own FreeRTOS task on core 0,
 * so printing and I2C reads in loop() (core 1) can't delay ECG samples.
 * The MAX30102 samples on its own clock and buffers in its FIFO.
 */

#include <Wire.h>
#include "MAX30105.h"        // SparkFun library, works for the MAX30102
#include "spo2_algorithm.h"  // SparkFun/Maxim SpO2 + HR algorithm, same library

static const char *FW_VERSION = "1.1.0";

// ---------------- Configuration ----------------

static const uint32_t SERIAL_BAUD = 115200;  // up to ~38 chars x 250 lines/s = ~9.5 kB/s, fits in 115200

// ECG (AD8232)
static const int ECG_OUT_PIN  = 36;  // GPIO36 (VP), ADC1
static const int LO_PLUS_PIN  = 32;  // leads-off LO+
static const int LO_MINUS_PIN = 33;  // leads-off LO-
static const uint32_t ECG_PERIOD_MS = 4;  // 250 Hz

// SpO2 (MAX30102)
static const int PIN_SDA = 21;
static const int PIN_SCL = 22;
static const byte LED_BRIGHTNESS = 60;     // 0-255. Lower if IR saturates, raise if the pulse is tiny.
static const byte SAMPLE_AVERAGE = 4;
static const byte LED_MODE       = 2;      // Red + IR
static const int  SAMPLE_RATE    = 400;    // 400 Hz / 4 averaged = 100 Hz output
static const int  PULSE_WIDTH    = 411;    // 18-bit
static const int  ADC_RANGE      = 16384;
static const uint32_t FINGER_IR_THRESHOLD = 50000;  // IR below this = no finger
static const uint8_t  MAX3010X_PART_ID    = 0x15;   // what readPartID() returns when the sensor is there

// How often to check the clip (ms)
static const uint32_t SENSOR_CHECK_MS = 1000;   // while connected: is it still there?
static const uint32_t SENSOR_RETRY_MS = 2000;   // while missing: try to connect again

// SpO2/HR algorithm input: 25 Hz (every 4 PPG samples averaged), 4 s window, update every 1 s
static const int ALGO_DECIMATION = 4;
static const int ALGO_WINDOW     = 100;
static const int ALGO_STEP       = 25;

static const uint32_t HEADER_EVERY_MS = 10000;
static const uint32_t ECG_STALL_MS    = 1000;   // no ECG sample for this long = restart

// STATUS bits
static const uint8_t ST_LEADS_OFF = 1;
static const uint8_t ST_NO_FINGER = 2;
static const uint8_t ST_NO_SENSOR = 4;

// ---------------- Globals ----------------

MAX30105 sensor;
QueueHandle_t ecgQueue;

bool sensorOk = false;
uint32_t lastSensorCheck = 0;

uint32_t irWin[ALGO_WINDOW];
uint32_t redWin[ALGO_WINDOW];
int winCount = 0;
int newSinceCalc = 0;

uint32_t irSum = 0, redSum = 0;
int sumCount = 0;

int32_t spo2Out = 0;
int32_t hrOut = 0;
bool fingerOn = false;

uint32_t lastRed = 0;
uint32_t lastIr = 0;
uint32_t ecgSampleCount = 0;
uint32_t lastEcgAt = 0;
uint32_t lastHeaderAt = 0;

// ---------------- Processing hooks ----------------
// These pass the signals straight through today. The team's filters go here later.
// Keep the raw columns as they are and print filtered values as NEW columns at the end.

uint16_t processEcg(uint16_t raw) {
  return raw;  // TODO (team): e.g. notch 60 Hz + band-pass 0.5-40 Hz
}

void processPpg(uint32_t &red, uint32_t &ir) {
  (void)red; (void)ir;  // TODO (team): e.g. motion/ambient-light rejection
}

// ---------------- ECG task (core 0, fixed 250 Hz) ----------------

void ecgTask(void *) {
  TickType_t lastWake = xTaskGetTickCount();
  for (;;) {
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(ECG_PERIOD_MS));

    uint16_t value = 0;
    if (digitalRead(LO_PLUS_PIN) == LOW && digitalRead(LO_MINUS_PIN) == LOW) {
      value = analogRead(ECG_OUT_PIN);
      if (value == 0) value = 1;  // keep 0 reserved for "electrode off"
    }
    xQueueSend(ecgQueue, &value, 0);
  }
}

// ---------------- SpO2 processing ----------------

void resetSpo2() {
  winCount = 0;
  newSinceCalc = 0;
  irSum = redSum = 0;
  sumCount = 0;
  spo2Out = 0;
  hrOut = 0;
}

void runAlgorithm() {
  int32_t spo2, hr;
  int8_t spo2Valid, hrValid;
  maxim_heart_rate_and_oxygen_saturation(irWin, ALGO_WINDOW, redWin,
                                         &spo2, &spo2Valid, &hr, &hrValid);

  spo2Out = (spo2Valid && spo2 >= 50 && spo2 <= 100) ? spo2 : 0;
  hrOut   = (hrValid && hr >= 30 && hr <= 220) ? hr : 0;
}

void handlePpgSample(uint32_t red, uint32_t ir) {
  fingerOn = ir >= FINGER_IR_THRESHOLD;
  if (!fingerOn) {
    resetSpo2();
    return;
  }

  // Average down to 25 Hz for the algorithm
  irSum += ir;
  redSum += red;
  if (++sumCount < ALGO_DECIMATION) return;

  uint32_t irAvg = irSum / ALGO_DECIMATION;
  uint32_t redAvg = redSum / ALGO_DECIMATION;
  irSum = redSum = 0;
  sumCount = 0;

  if (winCount < ALGO_WINDOW) {
    irWin[winCount] = irAvg;
    redWin[winCount] = redAvg;
    winCount++;
  } else {
    memmove(irWin, irWin + 1, (ALGO_WINDOW - 1) * sizeof(uint32_t));
    memmove(redWin, redWin + 1, (ALGO_WINDOW - 1) * sizeof(uint32_t));
    irWin[ALGO_WINDOW - 1] = irAvg;
    redWin[ALGO_WINDOW - 1] = redAvg;
  }

  if (winCount == ALGO_WINDOW && ++newSinceCalc >= ALGO_STEP) {
    newSinceCalc = 0;
    runAlgorithm();
  }
}

// ---------------- SpO2 clip: connect / reconnect ----------------

void markSensorLost() {
  sensorOk = false;
  fingerOn = false;
  lastRed = lastIr = 0;
  resetSpo2();
  Serial.println("# SpO2 sensor disconnected");
}

bool trySensor() {
  if (!sensor.begin(Wire, I2C_SPEED_FAST)) return false;
  sensor.setup(LED_BRIGHTNESS, SAMPLE_AVERAGE, LED_MODE,
               SAMPLE_RATE, PULSE_WIDTH, ADC_RANGE);
  sensor.clearFIFO();
  resetSpo2();
  sensorOk = true;
  Serial.println("# SpO2 sensor connected");
  return true;
}

void checkSensor(uint32_t now) {
  if (sensorOk) {
    if (now - lastSensorCheck < SENSOR_CHECK_MS) return;
    lastSensorCheck = now;
    if (sensor.readPartID() != MAX3010X_PART_ID) markSensorLost();
  } else {
    if (now - lastSensorCheck < SENSOR_RETRY_MS) return;
    lastSensorCheck = now;
    trySensor();
  }
}

void printHeader() {
  Serial.println("ms,ECG,RED,IR,O2SAT,BPM,STATUS");
}

// ---------------- Setup ----------------

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(200);
  Serial.printf("# TMU BioDesign ECG + SpO2 firmware v%s\n", FW_VERSION);
  Serial.println("# STATUS: 0 = ok, +1 ECG electrode off, +2 no finger, +4 SpO2 clip not connected");

  pinMode(LO_PLUS_PIN, INPUT);
  pinMode(LO_MINUS_PIN, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(ECG_OUT_PIN, ADC_11db);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setTimeOut(20);  // ms: a missing or unplugged clip can't stall the loop for long
  if (!trySensor()) {
    Serial.println("# SpO2 sensor not found - ECG keeps running, retrying every 2 s");
  }
  lastSensorCheck = millis();

  printHeader();
  lastHeaderAt = millis();

  ecgQueue = xQueueCreate(128, sizeof(uint16_t));
  xTaskCreatePinnedToCore(ecgTask, "ecg", 2048, nullptr, 2, nullptr, 0);
  lastEcgAt = millis();

  enableLoopWDT();  // restart the ESP32 if loop() ever stops running for 5 s
}

// ---------------- Loop (core 1) ----------------

void loop() {
  uint32_t now = millis();

  checkSensor(now);

  if (sensorOk) {
    sensor.check();
    while (sensor.available()) {
      uint32_t red = sensor.getFIFORed();
      uint32_t ir  = sensor.getFIFOIR();
      sensor.nextSample();
      processPpg(red, ir);
      lastRed = red;
      lastIr = ir;
      handlePpgSample(red, ir);
    }
  }

  if (now - lastHeaderAt >= HEADER_EVERY_MS) {
    printHeader();
    lastHeaderAt = now;
  }

  uint16_t raw;
  while (xQueueReceive(ecgQueue, &raw, 0) == pdTRUE) {
    lastEcgAt = now;
    uint16_t ecg = processEcg(raw);

    uint8_t status = 0;
    if (raw == 0) status |= ST_LEADS_OFF;
    if (!sensorOk) status |= ST_NO_SENSOR;
    else if (!fingerOn) status |= ST_NO_FINGER;

    Serial.printf("%lu,%u,%lu,%lu,%ld,%ld,%u\n",
                  (unsigned long)(ecgSampleCount * ECG_PERIOD_MS), ecg,
                  (unsigned long)lastRed, (unsigned long)lastIr,
                  (long)spo2Out, (long)hrOut, status);
    ecgSampleCount++;
  }

  if (now - lastEcgAt > ECG_STALL_MS) {
    Serial.println("# ECG sampling stopped - restarting");
    Serial.flush();
    ESP.restart();
  }

  delay(1);
}
