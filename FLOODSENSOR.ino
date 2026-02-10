#include <Wire.h> 
#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>

// 1. LCD Setup: Address 0x27 is standard for 16x2 screens
LiquidCrystal_I2C lcd(0x27, 16, 2);

// 2. GSM Setup: NodeMCU D6 (RX) and D7 (TX)
SoftwareSerial gsmSerial(12, 13); 

// 3. Pin Definitions
const int floatSwitch = 14; 
const int ledPin = LED_BUILTIN;

// --- NEW VARIABLES FOR TIMER ---
unsigned long lastSmsTime = 0;       // Tracks the time the last SMS was sent
const unsigned long REMINDER_INTERVAL = 120000; // 2 Minutes in milliseconds
bool alertSent = false;              // Tracks if the initial alert was sent

void setup() {
  pinMode(floatSwitch, INPUT_PULLUP); // Uses internal resistor for stability
  pinMode(ledPin, OUTPUT);
  
  // Initialize Serial for Computer and GSM
  Serial.begin(115200);
  gsmSerial.begin(115200); // Check if your module needs 9600 or 115200
  gsmSerial.println("AT+REBOOT");
  delay(2000);
  
  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("SYSTEM STARTING");
  lcd.setCursor(0, 1);
  lcd.print("CHECKING GSM...");
  
  delay(3000); 
  lcd.clear();
}

void loop() {
  // Listen to GSM/PC for debugging
  if (gsmSerial.available()) Serial.write(gsmSerial.read());
  if (Serial.available()) gsmSerial.write(Serial.read());

  int status = digitalRead(floatSwitch);
  unsigned long currentMillis = millis(); // Get current running time

  if (status == HIGH) { // Water Detected (Float is UP)
    digitalWrite(ledPin, HIGH); // Turn on Blue LED
    
    // Update LCD
    lcd.setCursor(0, 0);
    lcd.print("!! FLOODING !!  ");
    
    // --- ALERT LOGIC ---
    
    // CASE 1: First time detection (Immediate Alert)
    if (!alertSent) {
      lcd.setCursor(0, 1);
      lcd.print("SENDING ALERT...");
      
      sendSMS("WARNING: ya bumabaha na ya"); // Initial Message
      
      alertSent = true;           // Flag that we are in alert mode
      lastSmsTime = currentMillis; // Record the time
    } 
    
    // CASE 2: Still flooding + 2 Minutes have passed (Reminder Alert)
    else if (currentMillis - lastSmsTime >= REMINDER_INTERVAL) {
      lcd.setCursor(0, 1);
      lcd.print("SENDING REMINDER");
      
      sendSMS("REMINDER: FLOOD SENSOR HAS BEEN ALERTED (2 mins elapsed)"); // Reminder Message
      
      lastSmsTime = currentMillis; // Reset timer for the next 2 minutes
    }
    else {
      // Just show monitoring status while waiting for timer
      lcd.setCursor(0, 1);
      lcd.print("WATER IS HIGH   "); 
    }
  } 
  else { // Normal State (Dry)
    digitalWrite(ledPin, LOW); // Turn off Blue LED
    
    lcd.setCursor(0, 0);
    lcd.print("STATUS: NORMAL  ");
    lcd.setCursor(0, 1);
    lcd.print("MONITORING...   ");
    
    alertSent = false; // Reset flag so it can trigger again next flood
  }
  
  delay(500); // Reduced delay slightly to keep timer responsive
}

// Function to send text message via Air780E
void sendSMS(String message) {
  Serial.println("Sending SMS: " + message); // Debug print
  
  gsmSerial.println("AT+CMGF=1"); // Set SMS to text mode
  delay(500);

  // REPLACE WITH YOUR NUMBER
  gsmSerial.println("AT+CMGS=\"+[000][number]\"\r"); 
  delay(500);
  
  // FIX: Send the actual 'message' argument passed to the function
  gsmSerial.print("NOTICE: FLOOD SENSOR HAS BEEN ALERTED"); 
  delay(500);
  
  gsmSerial.write(26); // Ctrl+Z to send
  delay(3000);
  Serial.println("SMS Sent.");
}
