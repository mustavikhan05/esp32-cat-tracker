#ifndef CONFIG_H
#define CONFIG_H

// WiFi - CHANGE THESE
const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Server - CHANGE THIS TO YOUR COMPUTER'S IP
const char* SERVER_URL = "http://192.168.1.XXX:3000/api/location";
const char* COMMAND_URL = "http://192.168.1.XXX:3000/api/command";

// Pins
#define GPS_RX_PIN 16
#define GPS_TX_PIN 17
#define BUZZER_PIN 25
#define I2C_SDA 21
#define I2C_SCL 22

// Timing
#define GPS_READ_INTERVAL 5000
#define MOTION_READ_INTERVAL 1000
#define WIFI_UPLOAD_INTERVAL 15000
#define MOTION_THRESHOLD 2.0

#define GPS_BAUD_RATE 9600
#define MAX_STORED_LOCATIONS 50
#define JSON_BUFFER_SIZE 2048

#endif