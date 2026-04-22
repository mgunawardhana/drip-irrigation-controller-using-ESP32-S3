#include <Arduino.h>
#include <DHT.h>
#include <RTClib.h>
#include <WiFi.h>

// --- Pin definitions ---
#define MOISTURE_PIN   34   // Analog input (ADC1)
#define DHT_PIN        4    // DHT22 data pin
#define RELAY_PIN      5    // Relay IN pin (active LOW)
#define DHT_TYPE       DHT22

// --- Config ---
#define MOISTURE_THRESHOLD  2000   // Raw ADC: higher = drier (capacitive)
#define WATER_DURATION_MS   300000 // 5 minutes in ms
#define CHECK_INTERVAL_MS   60000  // Check every 60 seconds

// Watering schedule: hour & minute to start
#define WATER_HOUR    7
#define WATER_MINUTE  0

DHT dht(DHT_PIN, DHT_TYPE);
RTC_DS3231 rtc;

bool isWatering = false;
unsigned long waterStartTime = 0;

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH); // HIGH = relay OFF (active LOW relay)

  dht.begin();

  if (!rtc.begin()) {
    Serial.println("RTC not found!");
    while (1);
  }

  // Uncomment once to set time:
  // rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));

  Serial.println("Irrigation controller ready.");
}

void openValve() {
  digitalWrite(RELAY_PIN, LOW); // LOW = relay ON
  isWatering = true;
  waterStartTime = millis();
  Serial.println("Valve OPENED - watering started.");
}

void closeValve() {
  digitalWrite(RELAY_PIN, HIGH);
  isWatering = false;
  Serial.println("Valve CLOSED - watering done.");
}

void loop() {
  // If currently watering, check if duration elapsed
  if (isWatering) {
    if (millis() - waterStartTime >= WATER_DURATION_MS) {
      closeValve();
    }
    return;
  }

  // Read sensors
  int moisture = analogRead(MOISTURE_PIN);
  float temp = dht.readTemperature();
  float humidity = dht.readHumidity();
  DateTime now = rtc.now();

  Serial.printf("Time: %02d:%02d | Moisture: %d | Temp: %.1f°C | Humidity: %.1f%%\n",
                now.hour(), now.minute(), moisture, temp, humidity);

  // Check watering schedule
  bool scheduledTime = (now.hour() == WATER_HOUR && now.minute() == WATER_MINUTE);

  // Check moisture level (dry = high raw ADC value for capacitive sensor)
  bool soilDry = (moisture > MOISTURE_THRESHOLD);

  if (scheduledTime && soilDry) {
    Serial.println("Scheduled time + dry soil → opening valve.");
    openValve();
  } else if (scheduledTime && !soilDry) {
    Serial.println("Scheduled time but soil is wet → skipping.");
  }

  delay(CHECK_INTERVAL_MS);
}
