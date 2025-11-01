#include <BleKeyboard.h>
#include "BluetoothSerial.h"

// --- Matrix Setup (master half) ---
const uint8_t rowPins[5] = {32, 25, 22, 23, 5};
const uint8_t colPins[6] = {26, 14, 16, 15, 4, 27};

// Master’s keymap (left half)
char keymap[5][6] = {
  {'\v','1','2','3','4','5'},
  {'\t','q','w','e','r','t'},
  {'\f','a','s','d','f','g'},
  {'\b','z','x','c','v','b'},
  {'6','7',' ','\a','\r','\\'}
};

bool keyState[5][6];
bool lastKeyState[5][6];
bool ctrlHeld = false, shiftHeld = false, altHeld = false, guiHeld = false;

// Key repeat variables
unsigned long repeatDelay = 500;
unsigned long repeatRate  = 50;
unsigned long lastRepeatTime[5][6] = {0};

// --- BLE Keyboard ---
BleKeyboard bleKeyboard("ESP32 Split Keyboard", "YourName", 100);

// --- Bluetooth Serial (SPP) ---
BluetoothSerial SerialBT;

// --- Key Handling ---
void handleKeyPress(char k) {
  if (k == '\b') { bleKeyboard.press(KEY_LEFT_CTRL); ctrlHeld = true; }
  else if (k == '\f') { bleKeyboard.press(KEY_LEFT_SHIFT); shiftHeld = true; }
  else if (k == '\a') { bleKeyboard.press(KEY_RIGHT_ALT); altHeld = true; }
  else if (k == '\\') { bleKeyboard.press(KEY_LEFT_GUI); guiHeld = true; }
  else if (k == '\v') bleKeyboard.write(KEY_ESC);
  else if (k == '\r') bleKeyboard.write(KEY_BACKSPACE);

  else if (k == '\t') { // Tab / Alt+Tab
    if (altHeld) { bleKeyboard.press(KEY_TAB); bleKeyboard.release(KEY_TAB); }
    else bleKeyboard.write(KEY_TAB);
  }
  else if (isalpha(k)) { // Letters
    if (ctrlHeld) { bleKeyboard.press(k); bleKeyboard.release(k); }
    else if (shiftHeld) { bleKeyboard.press((char)toupper(k)); bleKeyboard.release((char)toupper(k)); }
    else { bleKeyboard.print(k); }
  }
  else if (k >= '0' && k <= '9') { bleKeyboard.print(k); } // Numbers
  else if (k == ' ') { bleKeyboard.write(' '); }           // Space
  else if (k == '\n') { bleKeyboard.write(KEY_RETURN); }   // Enter from slave
}

void handleKeyRelease(char k) {
  if (k == '\b') { bleKeyboard.release(KEY_LEFT_CTRL); ctrlHeld = false; }
  if (k == '\f') { bleKeyboard.release(KEY_LEFT_SHIFT); shiftHeld = false; }
  if (k == '\a') { bleKeyboard.release(KEY_RIGHT_ALT); altHeld = false; }
  if (k == '\\') { bleKeyboard.release(KEY_LEFT_GUI); guiHeld = false; }
}

// --- Setup ---
void setup() {
  Serial.begin(115200);

  // Init row pins
  for (uint8_t r = 0; r < 5; r++) {
    pinMode(rowPins[r], OUTPUT);
    digitalWrite(rowPins[r], HIGH);
  }

  // Init col pins
  for (uint8_t c = 0; c < 6; c++) {
    pinMode(colPins[c], INPUT_PULLUP);
  }

  // Start BLE keyboard
  bleKeyboard.begin();

  // Start Bluetooth SPP (server)
  SerialBT.begin("ESP32_Master");
  Serial.println("Master ready, waiting for slave...");
}

// --- Loop ---
void loop() {
  if (bleKeyboard.isConnected()) {
    unsigned long now = millis();

    // --- Scan master matrix ---
    for (uint8_t r = 0; r < 5; r++) {
      digitalWrite(rowPins[r], LOW);
      for (uint8_t c = 0; c < 6; c++) {
        bool pressed = (digitalRead(colPins[c]) == LOW);
        keyState[r][c] = pressed;

        char k = keymap[r][c];

        if (pressed && !lastKeyState[r][c]) {
          lastRepeatTime[r][c] = now + repeatDelay;
          handleKeyPress(k);
        }
        bool isModifier = (k == '\b' || k == '\f' || k == '\a' || k == '\\');
        if (pressed && lastKeyState[r][c] && !isModifier) {
          if (now >= lastRepeatTime[r][c]) {
            handleKeyPress(k);
            lastRepeatTime[r][c] = now + repeatRate;
          }
        }
        if (!pressed && lastKeyState[r][c]) {
          handleKeyRelease(k);
        }
        lastKeyState[r][c] = pressed;
      }
      digitalWrite(rowPins[r], HIGH);
    }

    // --- Handle data from slave ---
    while (SerialBT.available()) {
      String msg = SerialBT.readStringUntil('\n');
      msg.trim();

      int sep = msg.indexOf(',');
      if (sep == -1) continue;

      char k = msg.substring(0, sep)[0];
      int state = msg.substring(sep + 1).toInt();

      if (state == 1) handleKeyPress(k);
      else handleKeyRelease(k);
    }
  }

  delay(10);
}
