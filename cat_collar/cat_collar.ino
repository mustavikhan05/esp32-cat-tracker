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

TaskHandle_t gpsTaskHandle = NULL;
TaskHandle_t motionTaskHandle = NULL;
TaskHandle_t wifiTaskHandle = NULL;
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

GPSData currentGPS;
MotionData currentMotion;

// Function declarations
void buzzerAlert(int duration = 1000);

void gpsTask(void *parameter) {
  Serial.println("[GPS Task] Started");
  while (true) {
    while (gpsSerial.available() > 0) {
      gps.encode(gpsSerial.read());
    }
    if (gps.location.isUpdated() && gps.location.isValid()) {
      if (xSemaphoreTake(gpsMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        currentGPS.latitude = gps.location.lat();
        currentGPS.longitude = gps.location.lng();
        currentGPS.altitude = gps.altitude.meters();
        currentGPS.speed = gps.speed.kmph();
        currentGPS.valid = true;
        currentGPS.timestamp = millis();
        Serial.printf("[GPS] Lat: %.6f, Lon: %.6f\n", currentGPS.latitude, currentGPS.longitude);
        xSemaphoreGive(gpsMutex);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(GPS_READ_INTERVAL));
  }
}

void motionTask(void *parameter) {
  Serial.println("[Motion Task] Started");
  while (true) {
    sensors_event_t accel, gyro, temp;
    mpu.getEvent(&accel, &gyro, &temp);
    if (xSemaphoreTake(motionMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
      currentMotion.accelX = accel.acceleration.x;
      currentMotion.accelY = accel.acceleration.y;
      currentMotion.accelZ = accel.acceleration.z;
      currentMotion.gyroX = gyro.gyro.x;
      currentMotion.gyroY = gyro.gyro.y;
      currentMotion.gyroZ = gyro.gyro.z;
      float totalAccel = sqrt(pow(accel.acceleration.x, 2) + pow(accel.acceleration.y, 2) + pow(accel.acceleration.z, 2));
      float movementAccel = abs(totalAccel - 9.8);
      currentMotion.motionDetected = (movementAccel > MOTION_THRESHOLD);
      currentMotion.timestamp = millis();
      if (currentMotion.motionDetected) {
        Serial.printf("[Motion] Detected! %.2f m/s²\n", movementAccel);
      }
      xSemaphoreGive(motionMutex);
    }
    vTaskDelay(pdMS_TO_TICKS(MOTION_READ_INTERVAL));
  }
}

void wifiTask(void *parameter) {
  Serial.println("[WiFi Task] Started");

  // NEW: guard flag to prevent overlapping WiFi.begin()
  bool wifiConnecting = false;

  while (true) {

    /* =======================
       WIFI CONNECTION HANDLING
       ======================= */

    // WRONG: This block runs even while WiFi is already connecting
    /*
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("[WiFi] Reconnecting...");
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
    */

    // CORRECT: Only attempt connection if NOT already connecting
    if (WiFi.status() != WL_CONNECTED && !wifiConnecting) {

      wifiConnecting = true;
      Serial.println("[WiFi] Connecting...");

      // WRONG: disconnect without clearing state
      // WiFi.disconnect();

      // CORRECT: fully clear previous connection state
      WiFi.disconnect(true);
      vTaskDelay(pdMS_TO_TICKS(200));

      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

      int attempts = 0;
      while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        vTaskDelay(pdMS_TO_TICKS(500));
        Serial.print(".");
        attempts++;
      }

      if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("\n[WiFi] Connected! IP: %s\n",
                      WiFi.localIP().toString().c_str());
      } else {
        Serial.println("\n[WiFi] Failed");
      }

      wifiConnecting = false;
    }

    // If still not connected, wait before retrying
    if (WiFi.status() != WL_CONNECTED) {
      vTaskDelay(pdMS_TO_TICKS(5000));
      continue;
    }

    /* =======================
       JSON PAYLOAD BUILD
       ======================= */

    StaticJsonDocument<JSON_BUFFER_SIZE> doc;

    if (xSemaphoreTake(gpsMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
      if (currentGPS.valid) {
        doc["latitude"]  = currentGPS.latitude;
        doc["longitude"] = currentGPS.longitude;
        doc["altitude"]  = currentGPS.altitude;
        doc["speed"]     = currentGPS.speed;
      }
      xSemaphoreGive(gpsMutex);
    }

    if (xSemaphoreTake(motionMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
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

    /* =======================
       DATA UPLOAD
       ======================= */

    if (currentGPS.valid) {

      HTTPClient http;

      // WRONG: No timeout protection
      // http.begin(SERVER_URL);

      // CORRECT: set timeout to avoid blocking task forever
      http.begin(SERVER_URL);
      http.setTimeout(5000);
      http.addHeader("Content-Type", "application/json");

      String jsonString;
      serializeJson(doc, jsonString);

      int httpCode = http.POST(jsonString);

      if (httpCode > 0) {
        Serial.printf("[WiFi] Upload OK! Code: %d\n", httpCode);
      } else {
        Serial.printf("[WiFi] Upload failed: %s\n",
                      http.errorToString(httpCode).c_str());
      }

      http.end();

      /* =======================
         REMOTE COMMAND CHECK
         ======================= */

      HTTPClient httpCmd;

      // WRONG: No timeout
      // httpCmd.begin(COMMAND_URL);

      // CORRECT: add timeout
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

    // Yield properly to scheduler
    vTaskDelay(pdMS_TO_TICKS(WIFI_UPLOAD_INTERVAL));
  }
}

void buzzerAlert(int duration) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(duration);
  digitalWrite(BUZZER_PIN, LOW);
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("\n================================");
  Serial.println("ESP32 Cat Collar Tracker");
  Serial.println("================================\n");
  
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  buzzerAlert(200);
  
  Serial.println("[INIT] GPS...");
  gpsSerial.begin(GPS_BAUD_RATE, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  Serial.println("[INIT] GPS OK");
  
  Serial.println("[INIT] MPU-6050...");
  if (!mpu.begin()) {
    Serial.println("[ERROR] MPU6050 not found!");
    buzzerAlert(2000);
    while (1) delay(10);
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  Serial.println("[INIT] MPU-6050 OK");
  
  Serial.println("[INIT] WiFi...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\n[INIT] WiFi OK! IP: %s\n", WiFi.localIP().toString().c_str());
    buzzerAlert(100);
    delay(100);
    buzzerAlert(100);
  } else {
    Serial.println("\n[INIT] WiFi failed - will retry");
  }
  
  gpsMutex = xSemaphoreCreateMutex();
  motionMutex = xSemaphoreCreateMutex();
  if (gpsMutex == NULL || motionMutex == NULL) {
    Serial.println("[ERROR] Mutex creation failed!");
    while(1) delay(100);
  }
  
  currentGPS.valid = false;
  currentMotion.motionDetected = false;
  
  Serial.println("[INIT] Creating tasks...");
  xTaskCreatePinnedToCore(gpsTask, "GPS", 4096, NULL, 1, &gpsTaskHandle, 0);
  xTaskCreatePinnedToCore(motionTask, "Motion", 4096, NULL, 2, &motionTaskHandle, 0);
  xTaskCreatePinnedToCore(wifiTask, "WiFi", 8192, NULL, 3, &wifiTaskHandle, 1);
  
  Serial.println("\n================================");
  Serial.println("System Ready!");
  Serial.println("================================\n");
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(10000));
}