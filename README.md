# ESP32-Based Lineman Security System (GSM OTP Protection)

![Platform](https://img.shields.io/badge/Platform-ESP32-blue?logo=espressif&logoColor=white)
![Framework](https://img.shields.io/badge/Framework-Arduino%20IDE-00979D?logo=arduino&logoColor=white)
![Communication](https://img.shields.io/badge/Module-SIM800L%20GSM-red)
![License](https://img.shields.io/badge/License-MIT-lightgrey)

An IoT-based **Lineman Safety & Circuit Breaker Control System** built around the **ESP32** and **SIM800L GSM module**. Designed to prevent accidental line re-energization during electrical maintenance, the system locks power switching behind a **4-digit One-Time Password (OTP)** sent via SMS to the authorized lineman or supervisor's mobile phone.

> **Watch the full build tutorial on YouTube:** [Just Do Electronics](https://www.youtube.com/@JustDoElectronics)  
> **Full written guide & schematics:** [www.justdoelectronics.com](https://www.justdoelectronics.com)

---

## ⚠️ Electrical Safety Disclaimer

This repository demonstrates a **low-voltage educational prototype** using a 5V relay module. **Never** connect a hobby 5V relay module directly to high-voltage distribution lines. In real industrial or utility deployments, the relay output must only drive the low-voltage control coil of a certified industrial contactor, circuit breaker interlock, or lockout/tagout (LOTO) panel engineered to local electrical codes.

---

## Key Features

- **Dynamic OTP Verification:** Generates a fresh 4-digit random OTP on every Lock/Unlock request using the ESP32 hardware random generator.
- **GSM SMS Delivery & Alerts:** Uses a SIM800L module to transmit the OTP to the registered lineman/supervisor number and dispatch an alert SMS on unauthorized/wrong OTP attempts.
- **Local Status Display & Audio Feedback:** 16×2 I2C LCD displays real-time system states (`LINE LOCKED`, `ENTER OTP`, `ACCESS GRANTED`, `ACCESS DENIED`) paired with an active buzzer.
- **Relay Line Interlock:** Controls the circuit state (ON/OFF) through an optocoupled 5V relay module.
- **4×4 Matrix Keypad Input:** Dedicated physical keypad for triggering OTP requests and entering verification codes directly at the control box.

---

## Hardware Components

| Component | Specification / Model | Qty | Role in System |
| :--- | :--- | :---: | :--- |
| **Microcontroller** | ESP32 DevKit V1 (ESP32-WROOM-32) | 1 | Main controller, OTP generation, keypad scanning, I2C & UART control |
| **GSM Module** | SIM800L (Quad-Band 2G) + Antenna | 1 | Sends OTP and unauthorized-access SMS alerts |
| **LCD Display** | 16×2 Character LCD with I2C Backpack | 1 | Displays line status, OTP prompts, and access confirmation |
| **Keypad** | 4×4 Matrix Membrane/Tactile Keypad | 1 | Captures OTP requests and 4-digit code entry |
| **Relay Module** | 1-Channel 5V Optocoupled Relay | 1 | Switches the simulated load / contactor control coil |
| **Buzzer** | Active Piezo Buzzer (5V) | 1 | Audible feedback for keypresses, unlock confirmation, and wrong-OTP alarm |
| **Power Supply** | 3.7V 18650 Li-ion Battery + Charger + Switch | 1 Set | Supplies stable 3.7V–4.2V (2A peak) power dedicated to the SIM800L |

---

## Pin Configuration

> **Note:** Verify that the GPIO assignments below match the `#define` lines in your uploaded `.ino` sketch before powering the board.

| Component | Module Pin | ESP32 Pin | Notes |
| :--- | :--- | :--- | :--- |
| **SIM800L GSM** | `TXD` | `GPIO 16` (`RX2`) | Hardware `Serial2` RX |
| | `RXD` | `GPIO 17` (`TX2`) | Hardware `Serial2` TX |
| | `VCC` / `GND` | 18650 Battery `+` (`3.7V–4.2V`) / Common `GND` | Never power directly from ESP32 3.3V or 5V |
| **16×2 I2C LCD** | `SDA` / `SCL` | `GPIO 21` / `GPIO 22` | Default ESP32 I2C bus (`0x27` or `0x3F`) |
| | `VCC` / `GND` | `VIN` (`+5V`) / `GND` | 5V rail for crisp backlight |
| **5V Relay Module** | `IN` | `GPIO 19` | Set `RELAY_ACTIVE_LOW` in code to match your relay module |
| **Active Buzzer** | `+` / `-` | `GPIO 18` / `GND` | Digital alarm output |
| **4×4 Keypad (Rows)** | `R1, R2, R3, R4` | `GPIO 26, 25, 33, 32` | Matrix row pins |
| **4×4 Keypad (Cols)** | `C1, C2, C3, C4` | `GPIO 13, 12, 14, 27` | Matrix column pins |

---

## System Workflow

1. **System Idle:** The 16×2 LCD displays the current circuit state (`LINE LOCKED` / `SYSTEM READY`) while monitoring the keypad.
2. **OTP Request:** The lineman presses the designated request key (e.g., `D`) on the 4×4 keypad. The ESP32 generates a random 4-digit OTP.
3. **SMS Transmission:** The ESP32 commands the SIM800L to send the OTP via SMS to the pre-registered lineman/supervisor phone number.
4. **Verification:** The user enters the received 4-digit OTP on the keypad.
5. **Line Control & Alerting:**
   - **Valid OTP:** The buzzer confirms access, the LCD updates the status, and the relay toggles the line state (Lock/Unlock).
   - **Invalid OTP:** The LCD displays `ACCESS DENIED`, the buzzer sounds an alarm, and the SIM800L sends a security alert SMS to the registered number.

---

## Setup Instructions

### 1. Required Arduino Libraries
Install the following in **Arduino IDE → Tools → Manage Libraries**:
- **ESP32 Board Package** by Espressif Systems *(via Boards Manager)*
- **Keypad** by Mark Stanley & Alexander Brevig
- **LiquidCrystal_I2C** by Frank de Brabander

*(Note: This sketch communicates with the SIM800L using built-in `HardwareSerial` AT commands, so `TinyGSM` is not required unless you use a TinyGSM-based firmware variant.)*

### 2. Configure Mobile Number & Relay Logic
Open the `.ino` file and replace the placeholder number with the authorized lineman's mobile number (including country code):

```cpp
const char* PHONE_NUMBER = "+91XXXXXXXXXX";
