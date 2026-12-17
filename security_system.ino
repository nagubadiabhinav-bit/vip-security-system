// Home Security System - VIP 17910 Group 4
// Arduino UNO R4 WiFi version of the SystemVerilog FSM (security_system module).
// Same states and transitions as the Verilog:
//   S_IDLE -> S_ARM -> S_DIGIT1 -> S_DIGIT2 -> S_DIGIT3 -> S_DIGIT4 -> S_IDLE
//   wrong key in any DIGIT state -> back to S_DIGIT1
//   timeout in any DIGIT state   -> S_ALERT911 (stays there until the board is reset)
//
// No extra libraries needed. (The Keypad library is NOT used: on the UNO R4 it
// redefines INPUT_PULLUP, which leaves the button and keypad pins floating.)

// ---------- Settings you may want to change ----------
const char CODE[4] = {'7', '7', '9', '2'};     // same as correctKey in the Verilog (7-7-9-2)
const unsigned long TIMEOUT_MS = 10000;        // time allowed to enter the PIN (10 s)
#define USE_PIR 0                              // set to 1 only if the PIR sensor is wired to A3

// ---------- FSM states (declared before any function, so the Arduino IDE's
// automatic function prototypes can see the State type) ----------
enum State { S_IDLE, S_ARM, S_DIGIT1, S_DIGIT2, S_DIGIT3, S_DIGIT4, S_ALERT911 };
State state = S_IDLE;
unsigned long pinStart = 0;                    // when the PIN window opened

// ---------- Pins (match the Wiring tab of the BOM sheet) ----------
const byte ROWS = 4, COLS = 4;
byte rowPins[ROWS] = {2, 3, 4, 5};             // keypad connector pins 1-4
byte colPins[COLS] = {6, 7, 8, 9};             // keypad connector pins 5-8
const int GREEN_LED = 10;                      // open_LED  (disarmed)
const int BLUE_LED  = 11;                      // armed_LED
const int RED_LED   = 12;                      // alert_LED
const int BUZZER    = A0;                      // drives the PN2222 base through 1 k
const int ARM_BTN   = A1;                      // "armed" input, button to GND
const int DOOR_BTN  = A2;                      // "open" input, button to GND
const int PIR_PIN   = A3;                      // optional motion sensor

char keys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

// ---------- Simple keypad scanner ----------
// Rows are inputs with pull-ups. Each column is pulled LOW in turn;
// a row that reads LOW means the key at that row/column is pressed.
char readKeypadRaw() {
  for (byte c = 0; c < COLS; c++) {
    pinMode(colPins[c], OUTPUT);
    digitalWrite(colPins[c], LOW);
    delayMicroseconds(10);
    for (byte r = 0; r < ROWS; r++) {
      if (digitalRead(rowPins[r]) == LOW) {
        pinMode(colPins[c], INPUT);
        return keys[r][c];
      }
    }
    pinMode(colPins[c], INPUT);
  }
  return 0;
}

// Returns a key once per press (after it has been steady for 30 ms), else 0.
char getKey() {
  static char lastRaw = 0, stableKey = 0;
  static unsigned long changedAt = 0;
  char raw = readKeypadRaw();
  if (raw != lastRaw) { lastRaw = raw; changedAt = millis(); }
  if (millis() - changedAt >= 30 && raw != stableKey) {
    stableKey = raw;
    return raw;                                // 0 when a key is released
  }
  return 0;
}


const char* stateName(State s) {
  switch (s) {
    case S_IDLE:     return "IDLE (disarmed)";
    case S_ARM:      return "ARM (armed, watching sensors)";
    case S_DIGIT1:   return "DIGIT1 (enter PIN)";
    case S_DIGIT2:   return "DIGIT2";
    case S_DIGIT3:   return "DIGIT3";
    case S_DIGIT4:   return "DIGIT4";
    default:       return "ALERT911 (contacting authorities)";
  }
}

void setState(State s) {
  if (s != state) {
    state = s;
    Serial.print("State: ");
    Serial.println(stateName(state));
  }
}

// A button counts only if it is still pressed 30 ms later (filters glitches and bounce)
bool buttonPressed(int pin) {
  if (digitalRead(pin) != LOW) return false;
  delay(30);
  return digitalRead(pin) == LOW;
}

bool sensorTripped() {
  bool door = buttonPressed(DOOR_BTN);         // button pressed = door opened
#if USE_PIR
  bool motion = (digitalRead(PIR_PIN) == HIGH);
  return door || motion;
#else
  return door;
#endif
}

void setup() {
  Serial.begin(9600);
  delay(1500);                                 // give the Serial Monitor time to connect
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BLUE_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(ARM_BTN, INPUT_PULLUP);
  pinMode(DOOR_BTN, INPUT_PULLUP);
  for (byte r = 0; r < ROWS; r++) pinMode(rowPins[r], INPUT_PULLUP);
  for (byte c = 0; c < COLS; c++) pinMode(colPins[c], INPUT);
#if USE_PIR
  pinMode(PIR_PIN, INPUT);
#endif
  Serial.println("State: IDLE (disarmed)");
}

void loop() {
  char key = getKey();                         // one debounced event per press (new_press)
  bool isDigitKey = (key >= '0' && key <= '9');

  if (key) {                                   // show every key press in the Serial Monitor
    Serial.print("Key pressed: ");
    Serial.println(key);
  }

  switch (state) {
    case S_IDLE:
      if (buttonPressed(ARM_BTN)) setState(S_ARM);
      break;

    case S_ARM:
      if (sensorTripped()) {
        pinStart = millis();                   // counter starts when we enter S_DIGIT1
        setState(S_DIGIT1);
      }
      break;

    case S_DIGIT1:
    case S_DIGIT2:
    case S_DIGIT3:
    case S_DIGIT4:
      if (millis() - pinStart >= TIMEOUT_MS) {
        setState(S_ALERT911);
      } else if (isDigitKey) {
        int index = state - S_DIGIT1;            // which digit we are waiting for
        if (key == CODE[index]) {
          setState(state == S_DIGIT4 ? S_IDLE : (State)(state + 1));
        } else {
          setState(S_DIGIT1);                    // wrong key: start the PIN over
        }
      }
      break;

    case S_ALERT911:
      break;                                   // only the reset button leaves this state
  }

  // Outputs, same logic as the assign statements in the Verilog
  bool pinEntry = (state >= S_DIGIT1 && state <= S_DIGIT4);
  digitalWrite(GREEN_LED, state == S_IDLE);
  digitalWrite(BLUE_LED, state != S_IDLE);
  digitalWrite(RED_LED, state == S_ALERT911);

  if (state == S_ALERT911) {
    digitalWrite(BUZZER, HIGH);                // solid alarm
  } else if (pinEntry) {
    digitalWrite(BUZZER, (millis() / 250) % 4 == 0);  // short warning beep each second
  } else {
    digitalWrite(BUZZER, LOW);
  }
}
