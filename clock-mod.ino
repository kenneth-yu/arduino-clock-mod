#include <EEPROM.h>

const byte buttonPin = 13;
const byte ldrPin = A0;

const int darkAtOrBelow = 200;
const int brightAtOrAbove = 250;
const byte pressesToDark = 2;
const byte pressesToBright = 3;

const unsigned long pressMs = 175;
const unsigned long lightMustHoldMs = 10000;
const byte samplesPerReading = 16;
const unsigned long sampleGapMs = 20;

const int savedStateAddress = 0;
const char DARK = 'D';
const char BRIGHT = 'B';

char clockState;
unsigned long lastMatchedAt;

int readLight() {
  long total = 0;
  for (byte i = 0; i < samplesPerReading; i++) {
    total += analogRead(ldrPin);
    delay(sampleGapMs);
  }
  return total / samplesPerReading;
}

char stateFor(int light) {
  if (light <= darkAtOrBelow) return DARK;
  if (light >= brightAtOrAbove) return BRIGHT;
  return clockState;
}

void saveState(char state) {
  clockState = state;
  EEPROM.update(savedStateAddress, state);
}

void loadState() {
  clockState = EEPROM.read(savedStateAddress);
  if (clockState == DARK || clockState == BRIGHT) return;
  int midpoint = (darkAtOrBelow + brightAtOrAbove) / 2;
  saveState(readLight() < midpoint ? DARK : BRIGHT);
}

void pressButton(byte times) {
  for (byte i = 0; i < times; i++) {
    digitalWrite(buttonPin, HIGH);
    delay(pressMs);
    digitalWrite(buttonPin, LOW);
    delay(pressMs);
  }
}

void report(const char *message, int light) {
  Serial.print(message);
  Serial.print(clockState == DARK ? "dark" : "bright");
  Serial.print(" (light ");
  Serial.print(light);
  Serial.println(")");
}

void setup() {
  digitalWrite(buttonPin, LOW);
  pinMode(buttonPin, OUTPUT);
  Serial.begin(9600);
  loadState();
  report("Started, clock is set for ", readLight());
  lastMatchedAt = millis();
}

void loop() {
  int light = readLight();
  char wanted = stateFor(light);
  if (wanted == clockState) {
    lastMatchedAt = millis();
    return;
  }
  if (millis() - lastMatchedAt < lightMustHoldMs) return;

  pressButton(wanted == DARK ? pressesToDark : pressesToBright);
  saveState(wanted);
  report("Changed the clock to ", light);
  lastMatchedAt = millis();
}
