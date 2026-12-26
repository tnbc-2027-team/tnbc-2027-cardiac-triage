// Reads the BIOS blood pressure monitor over UART and prints clean values.
// ESP32 DevKit. Wiring: BIOS GND -> GND, BIOS Tx -> 1k resistor -> GPIO27
// Serial Monitor: 115200 baud. Nothing to type.
//
// Messages, all starting FD FD and ending 0D 0A, at 9600 baud:
//   FD FD FB hi lo 0D 0A          live cuff pressure (mmHg)   seen in captures
//   FD FD FC sys dia pulse 0D 0A  final result, sent 3 times  seen in captures
//   anything else                 printed as raw bytes so it can be decoded

#define BIOS_TX_PIN 27

struct BpResult { int sys, dia, pulse; };

uint8_t msg[16];
int len = 0;
BpResult lastResult = {0, 0, 0};
uint32_t lastResultMs = 0;
bool haveResult = false;

// ---- Put your own screen or triage code in these three functions ----
void onPressure(int mmHg) {
  Serial.printf("Cuff pressure: %d mmHg\n", mmHg);
}

void onResult(const BpResult &r) {
  Serial.println("==============================");
  Serial.printf("RESULT  %d / %d mmHg   pulse %d\n", r.sys, r.dia, r.pulse);
  Serial.println("==============================");
}

void onUnknown(const uint8_t *m, int n) {
  Serial.print("Unknown message:");
  for (int i = 0; i < n; i++) Serial.printf(" %02X", m[i]);
  Serial.println();
}
// ---------------------------------------------------------------------

void handleMessage() {
  if (msg[2] == 0xFB && len == 7) {
    onPressure(msg[3] * 256 + msg[4]);
  } else if (msg[2] == 0xFC && len == 8) {
    BpResult r = {msg[3], msg[4], msg[5]};
    if (r.sys <= r.dia || r.dia == 0) { onUnknown(msg, len); return; }
    // The BIOS repeats each result, so only report it once
    bool repeat = haveResult && millis() - lastResultMs < 2000 &&
                  r.sys == lastResult.sys && r.dia == lastResult.dia &&
                  r.pulse == lastResult.pulse;
    lastResult = r;
    lastResultMs = millis();
    haveResult = true;
    if (!repeat) onResult(r);
  } else {
    onUnknown(msg, len);
  }
}

void addByte(uint8_t b) {
  if (len < 2) {                       // wait for the FD FD header
    if (b == 0xFD) msg[len++] = b;
    else len = 0;
    return;
  }
  msg[len++] = b;
  int full = msg[2] == 0xFB ? 7 : msg[2] == 0xFC ? 8 : 0;
  bool ended = msg[len - 2] == 0x0D && msg[len - 1] == 0x0A;
  if (full) {
    if (len < full) return;            // fixed length, so data can't end it early
    if (ended) handleMessage();
    len = 0;                           // a damaged message is dropped
  } else if ((ended && len >= 5) || len == (int)sizeof(msg)) {
    handleMessage();
    len = 0;
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial1.begin(9600, SERIAL_8N1, BIOS_TX_PIN, -1);  // -1 = listen only
  Serial.println("Ready. Start a reading on the BIOS.");
}

void loop() {
  while (Serial1.available()) addByte(Serial1.read());
}
