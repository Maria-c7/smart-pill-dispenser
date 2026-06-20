#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <RTClib.h>
#include <Servo.h>


const int buttonPin = 7;
const int buzzerPin = 8;
const int servoPin = 9;
const int ledPin =13;

LiquidCrystal_I2C lcd(0x27, 16, 2); 
RTC_DS3231 rtc;
Servo dispenserServo;

// --- State Variables ---
bool alarmActive = false;
int lastDispenseMinute = -1; // Keeps track of the last minute a pill was dropped
int currentAngle = 0;        // Keeps track of the servo's current position

void setup() {
  // Pin Modes
  pinMode(buttonPin, INPUT); 
  pinMode(buzzerPin, OUTPUT);
  pinMode(ledPin, OUTPUT);

  // Initialize Servo
  dispenserServo.attach(servoPin);
  dispenserServo.write(currentAngle); // Start at 0 degrees

  // Initialize LCD
  lcd.init();
  lcd.backlight(); 
  
  // Initialize RTC
  if (!rtc.begin()) {
    lcd.print("RTC Not Found");
    while (1); 
  }

  // NOTE: If your time is wrong, uncomment the line below, upload once, 
  // then re-add the // and upload again!
  // rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
}

void loop() {
  DateTime now = rtc.now();

  // 1. Check if the current minute is a multiple of 5 (0, 5, 10, 15...)
  // AND make sure we haven't already dispensed a pill during this specific minute
  if (now.minute() % 2 == 0 && now.minute() != lastDispenseMinute) {
    alarmActive = true;
  }

  // 2. Handle Alarm State
  if (alarmActive) {
    // Display Alert
    lcd.setCursor(0, 0);
    lcd.print("Time for Pill!  ");
    lcd.setCursor(0, 1);
    lcd.print("Press Button... ");

    // Flash LED and Beep Buzzer
    digitalWrite(ledPin, HIGH);
    tone(buzzerPin, 1000); 
    delay(400);            
    digitalWrite(ledPin, LOW);
    noTone(buzzerPin);
    delay(400);            

    // Check if user pressed the button to dispense
    if (digitalRead(buttonPin) == HIGH) {
      alarmActive = false;
      dispensePill();
      
      // Record the exact minute the button was pressed so it doesn't trigger again immediately
      lastDispenseMinute = rtc.now().minute(); 
    }
  } 
  // 3. Handle Normal Display State (Idle)
  else {
    // Calculate what the next 5-minute interval will be for the display
    int nextMin = (now.minute() / 2 + 1) * 2;
    int nextHr = now.hour();
    if (nextMin >= 60) {
      nextMin = 0;
      nextHr = (nextHr + 1) % 24;
    }

    lcd.setCursor(0, 0);
    lcd.print("Next Pill: ");
    if (nextHr < 10) lcd.print('0');
    lcd.print(nextHr);
    lcd.print(':');
    if (nextMin < 10) lcd.print('0');
    lcd.print(nextMin);

    lcd.setCursor(0, 1);
    lcd.print("Time Now:  ");
    if (now.hour() < 10) lcd.print('0');
    lcd.print(now.hour());
    lcd.print(':');
    if (now.minute() < 10) lcd.print('0');
    lcd.print(now.minute());
    
    delay(100); 
  }
}

// --- Function to Dispense the Pill ---
void dispensePill() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Dispensing...");

  // Carousel Logic: Add 60 degrees to the current angle
  currentAngle = currentAngle + 60;
  
  // If we go past 180 degrees (which happens after 3 rotations), reset to 0
  if (currentAngle > 180) {
    currentAngle = 0;
  }

  // Move the servo to the new position
  dispenserServo.write(currentAngle); 
  delay(1500); // Give the pill time to fall
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Pill Dispensed!");
  delay(3000); 
  lcd.clear();
}
