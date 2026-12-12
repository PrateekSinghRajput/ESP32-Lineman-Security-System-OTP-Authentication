#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>


const char* PHONE_NUMBER = "+9188305848xx";  // Replace with your 10-digit mobile number

const bool RELAY_ACTIVE_LOW = true;


#define sim800l Serial

#define RELAY_PIN  14   // Orange wire -> Relay IN
#define BUZZER_PIN 27   // Purple wire -> Buzzer (+)

const byte ROWS = 4;
const byte COLS = 4;

char hexaKeys[ROWS][COLS] = {
  { '1', '2', '3', 'A' },
  { '4', '5', '6', 'B' },
  { '7', '8', '9', 'C' },
  { '*', '0', '#', 'D' }
};

// Keypad pins (Left to Right on ribbon cable: R1..R4, C1..C4)
byte rowPins[ROWS] = { 19, 18, 5, 17 };  // D19, D18, D5, TX2 (GPIO 17)
byte colPins[COLS] = { 16, 4, 2, 15 };   // RX2 (GPIO 16), D4, D2, D15

Keypad customKeypad = Keypad(makeKeymap(hexaKeys), rowPins, colPins, ROWS, COLS);
LiquidCrystal_I2C lcd(0x27, 16, 2);      

String otpString = "";

// ==========================================
// HELPER FUNCTIONS
// ==========================================
void setRelay(bool unlock) {
  if (RELAY_ACTIVE_LOW) {
    digitalWrite(RELAY_PIN, unlock ? LOW : HIGH);
  } else {
    digitalWrite(RELAY_PIN, unlock ? HIGH : LOW);
  }
}

void beep(int durationMs) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(durationMs);
  digitalWrite(BUZZER_PIN, LOW);
}

void updateLCD(const String& line1, const String& line2) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

void clearGsmBuffer() {
  while (sim800l.available()) {
    sim800l.read();
  }
}

// ==========================================
// GSM SMS FUNCTIONS (UART0: TX0 / RX0)
// ==========================================
void sendSMSMessage(const String& message) {
  clearGsmBuffer();
  sim800l.print("AT+CMGF=1\r\n");
  delay(300);
  sim800l.print("AT+CMGS=\"");
  sim800l.print(PHONE_NUMBER);
  sim800l.print("\"\r\n");
  delay(500);
  sim800l.print(message);
  delay(300);
  sim800l.write(26);  
  delay(3000);
  clearGsmBuffer();
}

void SendOTP_SMS() {
  String msg = "Your OTP is " + otpString + ". Type OTP and unlock the door.";
  sendSMSMessage(msg);
}

void SendWrongOTP_SMS() {
  sendSMSMessage("ALERT! Someone entered a wrong OTP for your door lock.");
}


void getOTP() {
  String entered = "";
  updateLCD("Enter OTP:", "* to Clear");

  bool firstKey = true;
  while (entered.length() < 4) {
    char key = customKeypad.getKey();
    if (key) {
      beep(60);

      if (key == '*') {
        entered = "";
        updateLCD("Enter OTP:", "");
        firstKey = false;
        continue;
      }

      if (key >= '0' && key <= '9') {
        if (firstKey) {
          lcd.setCursor(0, 1);
          lcd.print("                ");  // Clear hint text on first digit
          firstKey = false;
        }
        entered += key;
        lcd.setCursor(entered.length() - 1, 1);
        lcd.print(key);
      }
    }
    yield();  // Prevent ESP32 watchdog reset
  }

  delay(400);

  if (otpString == entered) {
    updateLCD("Access Granted", "Door Opening...");
    beep(150);
    setRelay(true);
    delay(5000);
    setRelay(false);
  } else {
    updateLCD("Access Failed", "Try Again !!!");
    for (int i = 0; i < 3; i++) {
      beep(300);
      delay(300);
    }
    SendWrongOTP_SMS();
  }

  delay(1500);
  lcd.clear();
}

// ==========================================
// SETUP & MAIN LOOP
// ==========================================
void setup() {
  // Initialize UART0 (RX0=GPIO 3, TX0=GPIO 1) for SIM800L
  sim800l.begin(9600, SERIAL_8N1, 3, 1);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  lcd.clear();

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  setRelay(false);
  digitalWrite(BUZZER_PIN, LOW);

  updateLCD("System Ready", "Init GSM...");
  delay(2500);

  sim800l.println("AT");
  delay(500);
  sim800l.println("AT+CMGF=1");
  delay(500);
  clearGsmBuffer();

  updateLCD("System Ready", "Press D for OTP");
  delay(1500);
}

void loop() {
  static bool showHome = true;
  if (showHome) {
    updateLCD("   OTP Based    ", "   Door Lock    ");
    showHome = false;
  }

  char customKey = customKeypad.getKey();
  if (customKey == 'D') {
    beep(100);
    int otp = 1000 + (esp_random() % 9000);
    otpString = String(otp);

    updateLCD("Sending OTP to", "Your Mobile...");
    SendOTP_SMS();

    updateLCD(" OTP Sent to", " Your Mobile");
    delay(1000);

    getOTP();
    showHome = true;
  }
}
