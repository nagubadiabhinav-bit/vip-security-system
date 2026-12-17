# Home Security System (Purdue SoCET VIP, Group 4)

A home security system designed as a finite state machine. The design was written in SystemVerilog and tested in an FPGA simulator, then rebuilt in C++ on an Arduino UNO R4 WiFi as a breadboard prototype.

Team: Pranshu Brahmbhatt, Ishan Kaneria, Alex Demirdjan, Abhinav Nagubadi, Pranav Kadiyala

## How it works

| State | What happens |
|---|---|
| IDLE | Disarmed (green LED). Pressing Arm moves to ARM. |
| ARM | Armed (blue LED). A door trigger moves to DIGIT1 and starts the timer. |
| DIGIT1 to DIGIT4 | The user enters the 4-digit PIN (7-7-9-2). A correct digit moves to the next state, a wrong digit goes back to DIGIT1, and the fourth correct digit returns to IDLE. |
| ALERT911 | The timer ran out before the PIN was entered (red LED). Only a reset clears it. |

## Repository layout

```
verilog/security_system.sv                  SystemVerilog design (top, FSM, counter, digit check)
arduino/security_system/security_system.ino Arduino UNO R4 WiFi version of the same FSM
```

## Running the Verilog

Load `verilog/security_system.sv` in the FPGA simulator. The `top` module maps the inputs as follows:

- `pb[9:0]`: digit buttons 0 to 9
- `pb[10]`: arm
- `pb[11]`: door trigger
- `green`, `blue`, `red`: disarmed, armed and alert LEDs

## Running the Arduino version

1. Install the Arduino IDE and the "Arduino UNO R4 Boards" package from the Boards Manager. No extra libraries are needed.
2. Open `arduino/security_system/security_system.ino`, select Arduino UNO R4 WiFi and its port, and upload.
3. Open the Serial Monitor at 9600 baud to see each state change and key press.

### Wiring

| Part | Arduino pin | Notes |
|---|---|---|
| 4x4 keypad, ribbon pins 1 to 8 | D2 to D9 | Pins counted left to right with the keys facing you |
| Green LED (disarmed) | D10 | Through a 1 kΩ resistor to GND |
| Blue LED (armed) | D11 | Through a 1 kΩ resistor to GND |
| Red LED (alert) | D12 | Through a 1 kΩ resistor to GND |
| Arm button | A1 | Other side to GND (internal pull-up) |
| Door button | A2 | Other side to GND (internal pull-up) |
| Buzzer (optional) | A0 | Through a PN2222 transistor, not directly from the pin |

The UNO R4 can supply only 8 mA per pin, so each LED uses a 1 kΩ resistor (about 3 mA).

## Notes on the hardware version

- The common Arduino Keypad library breaks the internal pull-ups on the UNO R4 and leaves the inputs floating, so this sketch scans the keypad itself.
- Physical buttons bounce, so the sketch only counts a press that is held steady for 30 ms.
- The PIN timeout is 10 seconds in both versions (`TIMEOUT_MS` in the sketch, and 1000 cycles of the 100 Hz clock in the Verilog).
- The PIN is 7-7-9-2 in both versions: `correctKey` in the Verilog and `CODE` near the top of the sketch.
