#include <Arduino.h>
#include <Wire.h>
#include <RTClib.h>


// 1. Pin Definitions
const int tempPin = A0;
const int vibPin = A1;
const int greenLED = 2;
const int yellowLED = 3;
const int redLED = 4;


// 2. Predictive Maintenance Variables
RTC_DS3231 rtc;
uint32_t lastUpdateTime;
float totalWearUnits = 0;


// --- TUNING PARAMETERS ---
// Lower this value to make the health drop faster for testing
const float MAX_WEAR_CAPACITY = 2000.0;
float healthPercentage = 100.0;


void setup() {
  Serial.begin(9600);


  // Initialize LEDs
  pinMode(greenLED, OUTPUT);
  pinMode(yellowLED, OUTPUT);
  pinMode(redLED, OUTPUT);


  // Quick LED Test (Lights up for 1 second)
  digitalWrite(greenLED, HIGH);
  digitalWrite(yellowLED, HIGH);
  digitalWrite(redLED, HIGH);
  delay(1000);
  digitalWrite(greenLED, LOW);
  digitalWrite(yellowLED, LOW);
  digitalWrite(redLED, LOW);


  // Initialize RTC
  if (!rtc.begin()) {
    Serial.println("Error: RTC Module not found!");
    while (1); // Halt if hardware is missing
  }


  // Ensure we have a starting time
  lastUpdateTime = rtc.now().unixtime();
  Serial.println("Monitoring System Online...");
}


void loop() {
  // --- A. DATA ACQUISITION ---
  DateTime now = rtc.now();
  int tempRead = analogRead(tempPin);
  int vibRead = analogRead(vibPin);
 
  // Calculate Time Delta (Seconds since last loop)
  uint32_t currentTime = now.unixtime();
  uint32_t deltaT = currentTime - lastUpdateTime;
  lastUpdateTime = currentTime;


  // Convert Sensors to Physical Units
  float voltage = tempRead * (5.0 / 1023.0);
  float tempC = (voltage - 0.5) * 100;
  float vibIntensity = map(vibRead, 0, 1023, 0, 100);


  // --- B. PREDICTIVE LOGIC (Stress Calculation) ---
  // Baseline stress is 1.0 (normal aging).
  // We add extra "punishment" for heat and vibration.
  float tempStress = (tempC > 40) ? (tempC - 40) * 0.5 : 0;
  float vibStress = (vibIntensity > 30) ? (vibIntensity - 30) * 0.8 : 0;
  float currentStressFactor = 1.0 + tempStress + vibStress;


  // Accumulate the wear over time
  totalWearUnits += (deltaT * currentStressFactor);
 
  // Calculate Health percentage based on history
  healthPercentage = 100.0 - (totalWearUnits / MAX_WEAR_CAPACITY * 100.0);
  if (healthPercentage < 0) healthPercentage = 0;


  // --- C. INDICATOR CONTROLS ---
  if (healthPercentage > 75.0) {
    digitalWrite(greenLED, HIGH);
    digitalWrite(yellowLED, LOW);
    digitalWrite(redLED, LOW);
  }
  else if (healthPercentage > 25.0) {
    digitalWrite(greenLED, LOW);
    digitalWrite(yellowLED, HIGH);
    digitalWrite(redLED, LOW);
  }
  else {
    digitalWrite(greenLED, LOW);
    digitalWrite(yellowLED, LOW);
    digitalWrite(redLED, HIGH);
  }


  // --- D. SERIAL MONITORING & LOGGING ---
  Serial.print("["); Serial.print(now.timestamp()); Serial.print("] ");
  Serial.print("Temp: "); Serial.print(tempC);
  Serial.print("C | Vib: "); Serial.print(vibIntensity);
  Serial.print("% | Stress Factor: "); Serial.print(currentStressFactor);
  Serial.print(" | HEALTH: "); Serial.print(healthPercentage);
  Serial.println("%");


  delay(1000); // 1 second intervals for historical accuracy
}
