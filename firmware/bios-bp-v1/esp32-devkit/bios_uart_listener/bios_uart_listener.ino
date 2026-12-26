// Listens to the empty Bluetooth pads on the BIOS monitor, using an ESP32 DevKit.
// It only listens: it never transmits to the BIOS board.
//
// Wiring (measure each pad first, nothing above 3.3 V):
//   BIOS GND    -> ESP32 GND
//   BIOS pad Tx -> 1k resistor -> GPIO27
//   BIOS pad Rx -> 1k resistor -> GPIO26
//   Leave Vcc and BT unconnected.
//
// Serial Monitor: 115200 baud. Type a letter and press Enter:
//   m = watch both pads for 90 s and work out the speed (take a BP reading now)
//   1..6 = set the speed by hand: 9600, 19200, 38400, 57600, 115200, 4800
// After that, anything received is printed as hex and decimal.

#define PAD_TX 27
#define PAD_RX 26

const long SPEEDS[] = {9600, 19200, 38400, 57600, 115200, 4800};
long speedNow = 9600;

void openPorts() {
  Serial1.end();
  Serial2.end();
  Serial1.begin(speedNow, SERIAL_8N1, PAD_TX, -1);  // -1 = no transmit pin
  Serial2.begin(speedNow, SERIAL_8N1, PAD_RX, -1);
  Serial.printf("Listening at %ld baud\n", speedNow);
}

long nearestSpeed(float bitUs) {
  long best = SPEEDS[0];
  float bestErr = 1e9;
  for (long s : SPEEDS) {
    float ideal = 1e6f / s;
    float err = fabsf(bitUs - ideal) / ideal;
    if (err < bestErr) { bestErr = err; best = s; }
  }
  return best;
}

void measure() {
  Serial1.end();
  Serial2.end();
  const int pins[2] = {PAD_TX, PAD_RX};
  const char *names[2] = {"Tx", "Rx"};
  int last[2];
  uint32_t lastEdge[2], shortest[2] = {0xFFFFFFFF, 0xFFFFFFFF}, edges[2] = {0, 0};
  for (int i = 0; i < 2; i++) {
    pinMode(pins[i], INPUT_PULLUP);
    last[i] = digitalRead(pins[i]);
    lastEdge[i] = micros();
  }
  Serial.println("Watching for 90 s. Take a BP reading now...");
  uint32_t start = millis();
  while (millis() - start < 90000) {
    for (int i = 0; i < 2; i++) {
      int v = digitalRead(pins[i]);
      if (v != last[i]) {
        uint32_t t = micros(), w = t - lastEdge[i];
        if (edges[i] > 0 && w >= 4 && w < shortest[i]) shortest[i] = w;
        edges[i]++;
        last[i] = v;
        lastEdge[i] = t;
      }
    }
  }
  int pick = edges[0] >= edges[1] ? 0 : 1;
  for (int i = 0; i < 2; i++)
    Serial.printf("Pad %s: %u level changes, ended %s\n", names[i],
                  (unsigned)edges[i], last[i] ? "HIGH" : "LOW");
  if (edges[pick] < 10 || shortest[pick] == 0xFFFFFFFF) {
    Serial.println("No serial data seen.");
  } else {
    Serial.printf("Shortest pulse %u us\n", (unsigned)shortest[pick]);
    speedNow = nearestSpeed(shortest[pick]);
    Serial.println("Speed set. Take another reading to see the data.");
  }
  openPorts();
}

void show(HardwareSerial &port, const char *name) {
  if (!port.available()) return;
  Serial.printf("[%lu ms] %s:", (unsigned long)millis(), name);
  uint32_t quiet = millis();
  int n = 0;
  while (millis() - quiet < 20 && n < 64) {
    if (port.available()) {
      int b = port.read();
      Serial.printf(" %02X(%d)", b, b);
      quiet = millis();
      n++;
    }
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Ready. Send m to start.");
  openPorts();
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'm') measure();
    if (c >= '1' && c <= '6') { speedNow = SPEEDS[c - '1']; openPorts(); }
  }
  show(Serial1, "Tx pad");
  show(Serial2, "Rx pad");
}
