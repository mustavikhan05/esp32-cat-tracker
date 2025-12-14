#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <TinyGPS++.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include "config.h"

TinyGPSPlus gps;
HardwareSerial gpsSerial(2);
Adafruit_MPU6050 mpu;

SemaphoreHandle_t gpsMutex;
SemaphoreHandle_t motionMutex;

struct GPSData {
  double latitude;
  double longitude;
  float altitude;
  float speed;
  bool valid;
  unsigned long timestamp;
};

struct MotionData {
  float accelX, accelY, accelZ;
  float gyroX, gyroY, gyroZ;
  bool motionDetected;
  unsigned long timestamp;
};

GPSData currentGPS = {};
MotionData currentMotion = {};

TaskHandle_t gpsTaskHandle = NULL;
TaskHandle_t motionTaskHandle = NULL;
TaskHandle_t wifiTaskHandle = NULL;

bool wifiConnecting = false;

// ===========================
// BUZZER ALERT
// ===========================
void buzzerAlert(int duration = 1000) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(duration);
  digitalWrite(BUZZER_PIN, LOW);
}

// ===========================
// GPS TASK
// ===========================
void gpsTask(void *parameter) {
  Serial.println("[GPS Task] Started");
  unsigned long lastStatusTime = 0;
  unsigned long lastDataTime = 0;
  int bytesReceived = 0;
  
  while (true) {
    // Read all available GPS data
    int available = gpsSerial.available();
    if (available > 0) {
      bytesReceived += available;
      lastDataTime = millis();
      while (gpsSerial.available() > 0) {
        gps.encode(gpsSerial.read());
      }
    }
    
    // Check for valid location
    if (gps.location.isUpdated() && gps.location.isValid()) {
      if (xSemaphoreTake(gpsMutex, pdMS_TO_TICKS(100))) {
        currentGPS.latitude = gps.location.lat();
        currentGPS.longitude = gps.location.lng();
        currentGPS.altitude = gps.altitude.meters();
        currentGPS.speed = gps.speed.kmph();
        currentGPS.valid = true;
        currentGPS.timestamp = millis();
        Serial.printf("[GPS] ✅ FIX! Lat: %.6f, Lon: %.6f, Alt: %.1fm, Speed: %.1f km/h\n", 
                      currentGPS.latitude, currentGPS.longitude, 
                      currentGPS.altitude, currentGPS.speed);
        xSemaphoreGive(gpsMutex);
      }
    }
    
    // Print diagnostic status every 10 seconds
    if (millis() - lastStatusTime > 10000) {
      lastStatusTime = millis();
      
      int satCount = gps.satellites.value();
      float hdop = gps.hdop.hdop();
      bool hasFix = gps.location.isValid();
      
      Serial.println("\n[GPS Status] ====================");
      Serial.printf("  Data received: %s (last: %lu ms ago)\n", 
                    (bytesReceived > 0 ? "YES" : "NO"),
                    (lastDataTime > 0 ? millis() - lastDataTime : 0));
      Serial.printf("  Satellites: %d", satCount);
      if (satCount == 0) {
        Serial.println(" ⚠️  NO SATELLITES - Need clear sky view!");
      } else if (satCount < 4) {
        Serial.printf(" ⚠️  Only %d satellites (need 4+ for fix)\n", satCount);
      } else {
        Serial.println(" ✅");
      }
      Serial.printf("  HDOP: %.1f", hdop);
      if (hdop > 50.0) {
        Serial.println(" ⚠️  Very poor signal");
      } else if (hdop > 5.0) {
        Serial.println(" ⚠️  Poor signal");
      } else {
        Serial.println(" ✅ Good");
      }
      Serial.printf("  Fix valid: %s\n", (hasFix ? "YES ✅" : "NO ⚠️"));
      if (hasFix) {
        Serial.printf("  Location: %.6f, %.6f\n", gps.location.lat(), gps.location.lng());
      } else {
        Serial.println("  Location: No fix yet");
        if (satCount == 0) {
          Serial.println("  💡 TIP: Move device outside or near window with clear sky view");
          Serial.println("  💡 TIP: First GPS fix can take 5-15 minutes (cold start)");
        } else if (satCount < 4) {
          Serial.println("  💡 TIP: More satellites needed - wait or move to better location");
        }
      }
      Serial.printf("  Chars processed: %lu\n", gps.charsProcessed());
      Serial.printf("  Sentences with fix: %lu\n", gps.sentencesWithFix());
      Serial.printf("  Failed checksum: %lu\n", gps.failedChecksum());
      Serial.println("================================\n");
      
      bytesReceived = 0; // Reset counter
    }
    
    vTaskDelay(pdMS_TO_TICKS(100)); // Check more frequently
  }
}

// ===========================
// MOTION TASK
// ===========================
void motionTask(void *parameter) {
  Serial.println("[Motion Task] Started");
  while (true) {
    sensors_event_t accel, gyro, temp;
    mpu.getEvent(&accel, &gyro, &temp);
    if (xSemaphoreTake(motionMutex, pdMS_TO_TICKS(100))) {
      currentMotion.accelX = accel.acceleration.x;
      currentMotion.accelY = accel.acceleration.y;
      currentMotion.accelZ = accel.acceleration.z;
      currentMotion.gyroX = gyro.gyro.x;
      currentMotion.gyroY = gyro.gyro.y;
      currentMotion.gyroZ = gyro.gyro.z;

      float totalAccel = sqrt(pow(accel.acceleration.x,2)+pow(accel.acceleration.y,2)+pow(accel.acceleration.z,2));
      currentMotion.motionDetected = abs(totalAccel - 9.8) > MOTION_THRESHOLD;
      currentMotion.timestamp = millis();

      if (currentMotion.motionDetected)
        Serial.printf("[Motion] Detected! %.2f m/s²\n", abs(totalAccel - 9.8));

      xSemaphoreGive(motionMutex);
    }
    vTaskDelay(pdMS_TO_TICKS(MOTION_READ_INTERVAL));
  }
}

// ===========================
// WIFI & UPLOAD TASK
// ===========================
void wifiTask(void *parameter) {
  Serial.println("[WiFi Task] Started");

  while (true) {
    // 1️⃣ CONNECT WIFI IF NOT CONNECTED
    if (WiFi.status() != WL_CONNECTED && !wifiConnecting) {
      wifiConnecting = true;
      Serial.println("[WiFi] Connecting...");

      WiFi.disconnect(true); // clear previous state
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

      unsigned long start = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
        Serial.print(".");
        vTaskDelay(pdMS_TO_TICKS(500));
      }

      if (WiFi.status() == WL_CONNECTED)
        Serial.printf("\n[WiFi] Connected! IP: %s\n", WiFi.localIP().toString().c_str());
      else
        Serial.println("\n[WiFi] Failed!");

      wifiConnecting = false;
    }

    // 2️⃣ UPLOAD DATA IF WIFI CONNECTED (GPS valid OR motion detected)
    if (WiFi.status() == WL_CONNECTED && (currentGPS.valid || currentMotion.motionDetected)) {
      StaticJsonDocument<JSON_BUFFER_SIZE> doc;

      if (xSemaphoreTake(gpsMutex, pdMS_TO_TICKS(50))) {
        doc["latitude"]  = currentGPS.latitude;
        doc["longitude"] = currentGPS.longitude;
        doc["altitude"]  = currentGPS.altitude;
        doc["speed"]     = currentGPS.speed;
        xSemaphoreGive(gpsMutex);
      }

      if (xSemaphoreTake(motionMutex, pdMS_TO_TICKS(50))) {
        doc["motion_detected"] = currentMotion.motionDetected;
        doc["accel_x"] = currentMotion.accelX;
        doc["accel_y"] = currentMotion.accelY;
        doc["accel_z"] = currentMotion.accelZ;
        doc["gyro_x"]  = currentMotion.gyroX;
        doc["gyro_y"]  = currentMotion.gyroY;
        doc["gyro_z"]  = currentMotion.gyroZ;
        xSemaphoreGive(motionMutex);
      }

      doc["timestamp"] = millis();
      doc["device_id"] = "cat_collar_001";

      HTTPClient http;
      http.begin(SERVER_URL);
      http.setTimeout(5000);
      http.addHeader("Content-Type", "application/json");

      String jsonString;
      serializeJson(doc, jsonString);

      int httpCode = http.POST(jsonString);

      if (httpCode > 0) {
        Serial.printf("[HTTP] POST OK, code: %d\n", httpCode);
        Serial.printf("[HTTP] Response: %s\n", http.getString().c_str());
      } else {
        Serial.printf("[HTTP] FAIL (%d)\n", httpCode);
      }

      http.end();
    }

    // 3️⃣ CHECK FOR REMOTE COMMANDS (works independently of GPS/motion)
    if (WiFi.status() == WL_CONNECTED) {
      HTTPClient httpCmd;
      httpCmd.begin(COMMAND_URL);
      httpCmd.setTimeout(3000);

      int cmdCode = httpCmd.GET();
      if (cmdCode == 200) {
        String response = httpCmd.getString();
        if (response.indexOf("\"buzzer\"") >= 0) {
          Serial.println("[Command] Buzzer triggered remotely!");
          buzzerAlert(1000);
        }
      }

      httpCmd.end();
    }

    vTaskDelay(pdMS_TO_TICKS(WIFI_UPLOAD_INTERVAL));
  }
}

// ===========================
// SETUP
// ===========================
void setup() {
  Serial.begin(115200);
  delay(2000);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // Buzzer test
  buzzerAlert(200);

  // GPS init
  Serial.println("[INIT] GPS...");
  Serial.printf("  Configuring Serial2: RX=%d, TX=%d, Baud=%d\n", GPS_RX_PIN, GPS_TX_PIN, GPS_BAUD_RATE);
  gpsSerial.begin(GPS_BAUD_RATE, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  
  // Test GPS serial port
  delay(500);
  if (gpsSerial.available() > 0) {
    Serial.println("  ✓ GPS serial port receiving data");
  } else {
    Serial.println("  ⚠ GPS serial port: no data yet (normal if GPS needs time to start)");
  }
  Serial.println("[INIT] GPS OK");

  // MPU init
  if (!mpu.begin()) {
    Serial.println("[ERROR] MPU6050 not found!");
    buzzerAlert(2000);
    while(1) delay(10);
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  Serial.println("[INIT] MPU-6050 OK");

  // WiFi init
  WiFi.mode(WIFI_STA);
  Serial.println("[INIT] WiFi Ready");

  // Mutexes
  gpsMutex = xSemaphoreCreateMutex();
  motionMutex = xSemaphoreCreateMutex();

  // Tasks
  xTaskCreatePinnedToCore(gpsTask, "GPS", 4096, NULL, 1, &gpsTaskHandle, 0);
  xTaskCreatePinnedToCore(motionTask, "Motion", 4096, NULL, 2, &motionTaskHandle, 0);
  xTaskCreatePinnedToCore(wifiTask, "WiFi", 8192, NULL, 3, &wifiTaskHandle, 1);

  Serial.println("[SYSTEM] Ready");
}

// ===========================
// LOOP
// ===========================
void loop() {
  vTaskDelay(pdMS_TO_TICKS(10000));
}
