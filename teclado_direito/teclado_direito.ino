#include <BleKeyboard.h>

// Matrix pins (same as master)
const uint8_t rowPins[5] = {19, 21, 22, 23, 25};
const uint8_t colPins[6] = {4, 14, 13, 27, 5, 16};

// Right side keymap
char keymap[5][6] = {
  {'6','7','8','9','0','-'},
  {'y','u','i','o','p','d'},
  {'h','j','k','l','b','c'},
  {'n','m',',','.','a',']'},
  {'\?','\\','\r','\f','5','4'}
};

bool keyState[5][6];
bool lastKeyState[5][6];

// Key repeat variables
unsigned long repeatDelay = 500;   // Initial delay before repeat (ms)
unsigned long repeatRate  = 50;    // Repeat rate (ms)
unsigned long lastRepeatTime[5][6] = {0};

BleKeyboard bleKeyboard("ESP32 Split Keyboard Right", "YourName", 100);

// --- Key Handling Functions ---
void handleKeyPress(char k) {
  // Special keys
  if (k == '\'') bleKeyboard.write(KEY_RETURN);         // Enter
  else if (k == '\?') bleKeyboard.write(KEY_CAPS_LOCK); // Caps Lock
  else if (k == '\\') bleKeyboard.write(KEY_HOME);      // Home
  else if (k == '\r') bleKeyboard.write(KEY_END);       // End
  else if (k == '\f') bleKeyboard.write(KEY_DELETE); 

  // Letters, numbers, symbols
  else if ((k >= 'a' && k <= 'z') || (k >= '0' && k <= '9') ||
           k == '-' || k == '[' || k == ']' || k == ';' || k == ',' ||
           k == '.' || k == '/' || k == '~') {
    bleKeyboard.print(k);
  }
  // Space
  else if (k == ' ') {
    bleKeyboard.write(' ');
  }
}

void setup() {
  Serial.begin(115200);

  // Initialize row pins as outputs
  for (uint8_t r = 0; r < 5; r++) {
    pinMode(rowPins[r], OUTPUT);
    digitalWrite(rowPins[r], HIGH); // inactive
  }

  // Initialize column pins as inputs with pullup
  for (uint8_t c = 0; c < 6; c++) {
    pinMode(colPins[c], INPUT_PULLUP);
  }

  bleKeyboard.begin();
}

void loop() {
  if (bleKeyboard.isConnected()) {
    unsigned long now = millis();
    for (uint8_t r = 0; r < 5; r++) {
      // Robust scan: set all rows HIGH, then current row LOW
      for (uint8_t i = 0; i < 5; i++) {
        digitalWrite(rowPins[i], HIGH);
      }
      digitalWrite(rowPins[r], LOW);
      delayMicroseconds(5);

      for (uint8_t c = 0; c < 6; c++) {
        bool pressed = (digitalRead(colPins[c]) == LOW);
        keyState[r][c] = pressed;

        // --- Key Press Logic (first press) ---
        if (pressed && !lastKeyState[r][c]) {
          lastRepeatTime[r][c] = now + repeatDelay; // Set up for repeat
          handleKeyPress(keymap[r][c]);
        }

        // --- Key Repeat Logic ---
        char k = keymap[r][c];
        // Only repeat for printable keys (not special function keys)
        if (pressed && lastKeyState[r][c] &&
            ( (k >= 'a' && k <= 'z') || (k >= '0' && k <= '9') ||
              k == '-' || k == '[' || k == ']' || k == ';' || k == ',' ||
              k == '.' || k == '/' || k == '~' || k == ' ' ) ) {
          if (now >= lastRepeatTime[r][c]) {
            handleKeyPress(k);
            lastRepeatTime[r][c] = now + repeatRate;
          }
        }

        lastKeyState[r][c] = pressed;
      }
      digitalWrite(rowPins[r], HIGH); // Deactivate row
    }
  }
  delay(10); // Debounce
}