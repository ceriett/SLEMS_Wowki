#include <SPI.h>
#include <Arduino.h>
#include <MFRC522.h>
#include <SD.h>
#include <RTClib.h>


// Pin Definitions
#define SS_PIN 10
#define RST_PIN 9
#define SD_CS 4
#define NOTIFY_PIN 8


#define MAX_TAGS 10


MFRC522 rfid(SS_PIN, RST_PIN);
RTC_DS1307 rtc;


// Multi-tag tracking arrays
String activeTags[MAX_TAGS];
uint32_t startTimes[MAX_TAGS];
bool isActive[MAX_TAGS];


// Function Prototypes
int findTagIndex(String id);
int getFreeSlot();
void logEvent(File f, String type, String id, DateTime dt, float duration);


void setup() {
  Serial.begin(9600);
  SPI.begin();
  rfid.PCD_Init();
 
  if (!rtc.begin()) {
    Serial.println(F("RTC not found!"));
  }


  pinMode(NOTIFY_PIN, OUTPUT);
  digitalWrite(NOTIFY_PIN, LOW);


  for (int i = 0; i < MAX_TAGS; i++) {
    isActive[i] = false;
  }


  if (!SD.begin(SD_CS)) {
    Serial.println(F("SD Card failed. Check wiring/formatting."));
    while (1);
  }


  // Initialize CSV with headers if it's a new file
  if (!SD.exists("LOG.CSV")) {
    File logFile = SD.open("LOG.CSV", FILE_WRITE);
    if (logFile) {
      logFile.println("Type,TagID,Date,Time,Duration_Hrs");
      logFile.close();
    }
  }


  Serial.println(F("System Ready. Scan a tag..."));
}


void loop() {
  // Look for new cards
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;


  DateTime now = rtc.now();
 
  // Convert UID to String with leading zeros for each byte
  String tagID = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    if(rfid.uid.uidByte[i] < 0x10) tagID += "0";
    tagID += String(rfid.uid.uidByte[i], HEX);
  }
  tagID.toUpperCase();


  File dataFile = SD.open("LOG.CSV", FILE_WRITE);


  if (dataFile) {
    int index = findTagIndex(tagID);


    if (index == -1) {
      // Logic: Item is being Borrowed
      int slot = getFreeSlot();
      if (slot != -1) {
        activeTags[slot] = tagID;
        startTimes[slot] = now.unixtime();
        isActive[slot] = true;


        logEvent(dataFile, "BORROW", tagID, now, 0.0);
        Serial.print(F("Borrowed: "));
        Serial.println(tagID);
      } else {
        Serial.println(F("Error: No free tracking slots."));
      }
    } else {
      // Logic: Item is being Returned
      uint32_t endTime = now.unixtime();
      uint32_t totalSeconds = endTime - startTimes[index];


      // Calculate broken down time for display
      int h = totalSeconds / 3600;
      int m = (totalSeconds % 3600) / 60;
      int s = totalSeconds % 60;


      // Log to SD as a float (hours) for spreadsheet analysis
      float durationHrs = totalSeconds / 3600.0;
      logEvent(dataFile, "RETURN", tagID, now, durationHrs);


      Serial.print(F("Returned: "));
      Serial.println(tagID);
     
      // Print formatted Duration: HH:MM:SS
      Serial.print(F("Session Duration: "));
      if(h < 10) Serial.print('0'); Serial.print(h); Serial.print(":");
      if(m < 10) Serial.print('0'); Serial.print(m); Serial.print(":");
      if(s < 10) Serial.print('0'); Serial.println(s);


      // Maintenance Alert (250 hour check)
      if (durationHrs >= 250.0) {
        digitalWrite(NOTIFY_PIN, HIGH);
        Serial.println(F("ALARM: Maintenance required for this item!"));
      } else {
        digitalWrite(NOTIFY_PIN, LOW); // Reset if under limit
      }


      isActive[index] = false; // Free the slot
    }
    dataFile.close();
  }


  delay(2000); // Prevent accidental double-reads
  rfid.PICC_HaltA();
}


int findTagIndex(String id) {
  for (int i = 0; i < MAX_TAGS; i++) {
    if (isActive[i] && activeTags[i] == id) return i;
  }
  return -1;
}


int getFreeSlot() {
  for (int i = 0; i < MAX_TAGS; i++) {
    if (!isActive[i]) return i;
  }
  return -1;
}


void logEvent(File f, String type, String id, DateTime dt, float duration) {
  f.print(type); f.print(",");
  f.print(id); f.print(",");
 
  // Uses built-in timestamp helpers for clean CSV formatting
  f.print(dt.timestamp(DateTime::TIMESTAMP_DATE)); f.print(",");
  f.print(dt.timestamp(DateTime::TIMESTAMP_TIME)); f.print(",");
 
  f.println(duration, 4); // Log with 4 decimal places for precision
}
