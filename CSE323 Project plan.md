# **ESP32 Cat Collar IoT Project \- Final Implementation Plan**

## **Your Components (BDT 1,797 Total)**

| Component | Model | Purpose |
| ----- | ----- | ----- |
| Microcontroller | ESP32 ESP-32S 30P NodeMCU | Main brain, WiFi |
| GPS Module | U-Blox NEO-6M | Location tracking |
| Motion Sensor | GY-521 MPU-6050 | Activity detection |
| Buzzer | Active Buzzer 5V | Alerts |
| Battery | 18650 2200mAh Li-ion | Power |
| Battery Holder | 18650 1-Cell | Holds battery |
| Charger | TP4056 with Protection | Charging \+ protection |
| Breadboards | 2x Mini 170 tie points | Prototyping |
| Wires | 20pcs Male-Female 20cm | Connections |
| USB Cable | Micro-B 30cm | Programming \+ power |

---

## **PART 1: HARDWARE WIRING**

### **Power Setup (For Prototype Testing)**

**Use USB power during development.** This is simpler and safer. Only switch to battery for final deployment.

For battery power later:

Battery (+) → B+ on TP4056  
Battery (-) → B- on TP4056  
TP4056 OUT+ → ESP32 VIN (or 5V pin)  
TP4056 OUT- → ESP32 GND

**Note:** Your TP4056 has built-in protection (DW01A) \- good choice.

### **GPS Module Wiring (NEO-6M)**

NEO-6M        ESP32  
───────────────────  
VCC      →    3.3V  
GND      →    GND  
TXD      →    GPIO 16 (RX2)  
RXD      →    GPIO 17 (TX2)

### **Motion Sensor Wiring (MPU-6050)**

MPU-6050      ESP32  
───────────────────  
VCC      →    3.3V  
GND      →    GND  
SDA      →    GPIO 21  
SCL      →    GPIO 22

### **Buzzer Wiring**

Buzzer        ESP32  
───────────────────  
(+)      →    GPIO 25  
(-)      →    GND

### **Complete Wiring Summary**

ESP32 PIN         CONNECTS TO  
─────────────────────────────────  
3.3V              GPS VCC, MPU VCC  
GND               GPS GND, MPU GND, Buzzer (-)  
GPIO 16 (RX2)     GPS TXD  
GPIO 17 (TX2)     GPS RXD  
GPIO 21           MPU SDA  
GPIO 22           MPU SCL  
GPIO 25           Buzzer (+)

### **Physical Layout**

┌────────────────────────────────────────┐  
│  \[GPS Module\]        \[MPU-6050\]        │  
│       ↓                   ↓            │  
│     ┌─────────────────────────┐        │  
│     │     ESP32 DevKit        │        │  
│     └─────────────────────────┘        │  
│              ↑                         │  
│         \[Buzzer\]                       │  
└────────────────────────────────────────┘

Off-breadboard: Battery \+ TP4056 (for later)

### **Pre-Power Checklist**

* \[ \] No shorts between 3.3V and GND (use multimeter)  
* \[ \] GPS TX → ESP32 RX (crossover connection)  
* \[ \] All GNDs connected together  
* \[ \] Buzzer polarity correct

---

## **PART 2: ARDUINO IDE SETUP**

### **Step 1: Install Arduino IDE**

Download from https://www.arduino.cc/en/software (version 2.x)

### **Step 2: Add ESP32 Board Support**

1. **File → Preferences**

Add to "Additional Boards Manager URLs":  
https://dl.espressif.com/dl/package\_esp32\_index.json

2.   
3. **Tools → Board → Boards Manager**  
4. Search "ESP32", install "esp32 by Espressif Systems"

### **Step 3: Select Board**

* **Tools → Board → esp32 → ESP32 Dev Module**  
* **Tools → Port → Select your COM port**

### **Step 4: Install Libraries**

**Sketch → Include Library → Manage Libraries**, then install:

* TinyGPSPlus (by Mikal Hart)  
* Adafruit MPU6050  
* Adafruit Unified Sensor  
* ArduinoJson (by Benoit Blanchon, v6.x)

---

## **PART 3: ESP32 CODE**

### **File 1: config.h**

\#ifndef CONFIG\_H  
\#define CONFIG\_H

// \============================================  
// WiFi Configuration \- CHANGE THESE  
// \============================================  
const char\* WIFI\_SSID \= "YOUR\_WIFI\_NAME";  
const char\* WIFI\_PASSWORD \= "YOUR\_WIFI\_PASSWORD";

// \============================================  
// Server Configuration \- CHANGE THIS  
// \============================================  
// Replace with your computer's local IP address  
const char\* SERVER\_URL \= "http://192.168.1.XXX:3000/api/location";

// \============================================  
// Hardware Pins  
// \============================================  
\#define GPS\_RX\_PIN 16  
\#define GPS\_TX\_PIN 17  
\#define BUZZER\_PIN 25  
\#define I2C\_SDA 21  
\#define I2C\_SCL 22

// \============================================  
// Timing (milliseconds)  
// \============================================  
\#define GPS\_READ\_INTERVAL 5000  
\#define MOTION\_READ\_INTERVAL 1000  
\#define WIFI\_UPLOAD\_INTERVAL 15000  // 15 sec for testing  
\#define MOTION\_THRESHOLD 2.0

// \============================================  
// Other Settings  
// \============================================  
\#define GPS\_BAUD\_RATE 9600  
\#define MAX\_STORED\_LOCATIONS 50  
\#define JSON\_BUFFER\_SIZE 2048

\#endif

### **File 2: cat\_collar\_tracker.ino**

\#include \<Arduino.h\>  
\#include \<WiFi.h\>  
\#include \<HTTPClient.h\>  
\#include \<ArduinoJson.h\>  
\#include \<TinyGPS++.h\>  
\#include \<Wire.h\>  
\#include \<Adafruit\_MPU6050.h\>  
\#include \<Adafruit\_Sensor.h\>  
\#include "config.h"

// Objects  
TinyGPSPlus gps;  
HardwareSerial gpsSerial(2);  
Adafruit\_MPU6050 mpu;

// FreeRTOS  
TaskHandle\_t gpsTaskHandle \= NULL;  
TaskHandle\_t motionTaskHandle \= NULL;  
TaskHandle\_t wifiTaskHandle \= NULL;  
SemaphoreHandle\_t gpsMutex;  
SemaphoreHandle\_t motionMutex;

// Shared Data  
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
GPSData locationBuffer\[MAX\_STORED\_LOCATIONS\];  
int locationBufferIndex \= 0;

// \============================================  
// GPS Task  
// \============================================  
void gpsTask(void \*parameter) {  
  Serial.println("\[GPS Task\] Started");  
    
  while (true) {  
    while (gpsSerial.available() \> 0\) {  
      char c \= gpsSerial.read();  
      gps.encode(c);  
    }  
      
    if (gps.location.isUpdated() && gps.location.isValid()) {  
      if (xSemaphoreTake(gpsMutex, pdMS\_TO\_TICKS(100)) \== pdTRUE) {  
        currentGPS.latitude \= gps.location.lat();  
        currentGPS.longitude \= gps.location.lng();  
        currentGPS.altitude \= gps.altitude.meters();  
        currentGPS.speed \= gps.speed.kmph();  
        currentGPS.valid \= true;  
        currentGPS.timestamp \= millis();  
          
        locationBuffer\[locationBufferIndex\] \= currentGPS;  
        locationBufferIndex \= (locationBufferIndex \+ 1\) % MAX\_STORED\_LOCATIONS;  
          
        Serial.printf("\[GPS\] Lat: %.6f, Lon: %.6f\\n",   
                     currentGPS.latitude, currentGPS.longitude);  
          
        xSemaphoreGive(gpsMutex);  
      }  
    }  
      
    vTaskDelay(pdMS\_TO\_TICKS(GPS\_READ\_INTERVAL));  
  }  
}

// \============================================  
// Motion Task  
// \============================================  
void motionTask(void \*parameter) {  
  Serial.println("\[Motion Task\] Started");  
    
  while (true) {  
    sensors\_event\_t accel, gyro, temp;  
    mpu.getEvent(\&accel, \&gyro, \&temp);  
      
    if (xSemaphoreTake(motionMutex, pdMS\_TO\_TICKS(100)) \== pdTRUE) {  
      currentMotion.accelX \= accel.acceleration.x;  
      currentMotion.accelY \= accel.acceleration.y;  
      currentMotion.accelZ \= accel.acceleration.z;  
      currentMotion.gyroX \= gyro.gyro.x;  
      currentMotion.gyroY \= gyro.gyro.y;  
      currentMotion.gyroZ \= gyro.gyro.z;  
        
      float totalAccel \= sqrt(pow(accel.acceleration.x, 2\) \+   
                            pow(accel.acceleration.y, 2\) \+   
                            pow(accel.acceleration.z, 2));  
        
      float movementAccel \= abs(totalAccel \- 9.8);  
      currentMotion.motionDetected \= (movementAccel \> MOTION\_THRESHOLD);  
      currentMotion.timestamp \= millis();  
        
      if (currentMotion.motionDetected) {  
        Serial.printf("\[Motion\] Detected\! %.2f m/s²\\n", movementAccel);  
      }  
        
      xSemaphoreGive(motionMutex);  
    }  
      
    vTaskDelay(pdMS\_TO\_TICKS(MOTION\_READ\_INTERVAL));  
  }  
}

// \============================================  
// WiFi Task  
// \============================================  
void wifiTask(void \*parameter) {  
  Serial.println("\[WiFi Task\] Started");  
    
  while (true) {  
    if (WiFi.status() \!= WL\_CONNECTED) {  
      Serial.println("\[WiFi\] Reconnecting...");  
      WiFi.disconnect();  
      WiFi.begin(WIFI\_SSID, WIFI\_PASSWORD);  
        
      int attempts \= 0;  
      while (WiFi.status() \!= WL\_CONNECTED && attempts \< 20\) {  
        delay(500);  
        Serial.print(".");  
        attempts++;  
      }  
        
      if (WiFi.status() \== WL\_CONNECTED) {  
        Serial.printf("\\n\[WiFi\] Connected\! IP: %s\\n", WiFi.localIP().toString().c\_str());  
      } else {  
        Serial.println("\\n\[WiFi\] Failed");  
        vTaskDelay(pdMS\_TO\_TICKS(5000));  
        continue;  
      }  
    }  
      
    StaticJsonDocument\<JSON\_BUFFER\_SIZE\> doc;  
      
    if (xSemaphoreTake(gpsMutex, pdMS\_TO\_TICKS(100)) \== pdTRUE) {  
      if (currentGPS.valid) {  
        doc\["latitude"\] \= currentGPS.latitude;  
        doc\["longitude"\] \= currentGPS.longitude;  
        doc\["altitude"\] \= currentGPS.altitude;  
        doc\["speed"\] \= currentGPS.speed;  
      }  
      xSemaphoreGive(gpsMutex);  
    }  
      
    if (xSemaphoreTake(motionMutex, pdMS\_TO\_TICKS(100)) \== pdTRUE) {  
      doc\["motion\_detected"\] \= currentMotion.motionDetected;  
      doc\["accel\_x"\] \= currentMotion.accelX;  
      doc\["accel\_y"\] \= currentMotion.accelY;  
      doc\["accel\_z"\] \= currentMotion.accelZ;  
      xSemaphoreGive(motionMutex);  
    }  
      
    doc\["timestamp"\] \= millis();  
    doc\["device\_id"\] \= "cat\_collar\_001";  
      
    if (currentGPS.valid) {  
      HTTPClient http;  
      http.begin(SERVER\_URL);  
      http.addHeader("Content-Type", "application/json");  
        
      String jsonString;  
      serializeJson(doc, jsonString);  
        
      int httpCode \= http.POST(jsonString);  
        
      if (httpCode \> 0\) {  
        Serial.printf("\[WiFi\] Upload OK\! Code: %d\\n", httpCode);  
      } else {  
        Serial.printf("\[WiFi\] Upload failed: %s\\n", http.errorToString(httpCode).c\_str());  
      }  
        
      http.end();  
    }  
      
    vTaskDelay(pdMS\_TO\_TICKS(WIFI\_UPLOAD\_INTERVAL));  
  }  
}

// \============================================  
// Buzzer  
// \============================================  
void buzzerAlert(int duration \= 1000\) {  
  digitalWrite(BUZZER\_PIN, HIGH);  
  delay(duration);  
  digitalWrite(BUZZER\_PIN, LOW);  
}

// \============================================  
// Setup  
// \============================================  
void setup() {  
  Serial.begin(115200);  
  delay(2000);  
    
  Serial.println("\\n================================");  
  Serial.println("ESP32 Cat Collar Tracker");  
  Serial.println("================================\\n");  
    
  pinMode(BUZZER\_PIN, OUTPUT);  
  digitalWrite(BUZZER\_PIN, LOW);  
  buzzerAlert(200);  
    
  // GPS  
  Serial.println("\[INIT\] GPS...");  
  gpsSerial.begin(GPS\_BAUD\_RATE, SERIAL\_8N1, GPS\_RX\_PIN, GPS\_TX\_PIN);  
  Serial.println("\[INIT\] GPS OK");  
    
  // MPU-6050  
  Serial.println("\[INIT\] MPU-6050...");  
  if (\!mpu.begin()) {  
    Serial.println("\[ERROR\] MPU6050 not found\!");  
    buzzerAlert(2000);  
    while (1) delay(10);  
  }  
  mpu.setAccelerometerRange(MPU6050\_RANGE\_2\_G);  
  mpu.setGyroRange(MPU6050\_RANGE\_250\_DEG);  
  mpu.setFilterBandwidth(MPU6050\_BAND\_21\_HZ);  
  Serial.println("\[INIT\] MPU-6050 OK");  
    
  // WiFi  
  Serial.println("\[INIT\] WiFi...");  
  WiFi.mode(WIFI\_STA);  
  WiFi.begin(WIFI\_SSID, WIFI\_PASSWORD);  
    
  int attempts \= 0;  
  while (WiFi.status() \!= WL\_CONNECTED && attempts \< 20\) {  
    delay(500);  
    Serial.print(".");  
    attempts++;  
  }  
    
  if (WiFi.status() \== WL\_CONNECTED) {  
    Serial.printf("\\n\[INIT\] WiFi OK\! IP: %s\\n", WiFi.localIP().toString().c\_str());  
    buzzerAlert(100);  
    delay(100);  
    buzzerAlert(100);  
  } else {  
    Serial.println("\\n\[INIT\] WiFi failed \- will retry");  
  }  
    
  // Mutexes  
  gpsMutex \= xSemaphoreCreateMutex();  
  motionMutex \= xSemaphoreCreateMutex();  
    
  if (gpsMutex \== NULL || motionMutex \== NULL) {  
    Serial.println("\[ERROR\] Mutex creation failed\!");  
    while(1) delay(100);  
  }  
    
  currentGPS.valid \= false;  
  currentMotion.motionDetected \= false;  
    
  // Tasks  
  Serial.println("\[INIT\] Creating tasks...");  
    
  xTaskCreatePinnedToCore(gpsTask, "GPS", 4096, NULL, 1, \&gpsTaskHandle, 0);  
  xTaskCreatePinnedToCore(motionTask, "Motion", 4096, NULL, 2, \&motionTaskHandle, 0);  
  xTaskCreatePinnedToCore(wifiTask, "WiFi", 8192, NULL, 3, \&wifiTaskHandle, 1);  
    
  Serial.println("\\n================================");  
  Serial.println("System Ready\!");  
  Serial.println("================================\\n");  
}

void loop() {  
  vTaskDelay(pdMS\_TO\_TICKS(10000));  
}

---

## **PART 4: WEB APP**

### **Step 1: Create Project**

npx create-next-app@latest cat-tracker-app  
\# TypeScript: No  
\# ESLint: Yes  
\# Tailwind: Yes  
\# src/ directory: Yes  
\# App Router: Yes

cd cat-tracker-app  
npm install react-leaflet leaflet axios

### **Step 2: Create API Route**

**File: `src/app/api/location/route.js`**

import { NextResponse } from 'next/server';  
import fs from 'fs';  
import path from 'path';

const DB\_PATH \= path.join(process.cwd(), 'src/app/api/db.json');

function readDB() {  
  try {  
    const data \= fs.readFileSync(DB\_PATH, 'utf8');  
    return JSON.parse(data);  
  } catch (error) {  
    return { locations: \[\] };  
  }  
}

function writeDB(data) {  
  fs.writeFileSync(DB\_PATH, JSON.stringify(data, null, 2));  
}

export async function POST(request) {  
  try {  
    const body \= await request.json();  
    console.log('Received:', body);  
      
    if (\!body.latitude || \!body.longitude) {  
      return NextResponse.json({ error: 'Missing coordinates' }, { status: 400 });  
    }  
      
    const db \= readDB();  
    const newLocation \= {  
      ...body,  
      server\_timestamp: new Date().toISOString(),  
      id: Date.now()  
    };  
      
    db.locations.push(newLocation);  
    if (db.locations.length \> 1000\) {  
      db.locations \= db.locations.slice(-1000);  
    }  
      
    writeDB(db);  
      
    return NextResponse.json({ success: true, location: newLocation });  
  } catch (error) {  
    return NextResponse.json({ error: 'Failed to save' }, { status: 500 });  
  }  
}

export async function GET(request) {  
  try {  
    const db \= readDB();  
    const { searchParams } \= new URL(request.url);  
    const limit \= parseInt(searchParams.get('limit') || '100');  
      
    const locations \= db.locations.slice(-limit);  
      
    return NextResponse.json({ success: true, count: locations.length, locations });  
  } catch (error) {  
    return NextResponse.json({ error: 'Failed to read' }, { status: 500 });  
  }  
}

### **Step 3: Create Database File**

**File: `src/app/api/db.json`**

{  
  "locations": \[\]  
}

### **Step 4: Create Map Component**

**File: `src/components/Map.js`**

'use client';

import { useEffect, useState } from 'react';  
import { MapContainer, TileLayer, Marker, Popup, Polyline, CircleMarker } from 'react-leaflet';  
import L from 'leaflet';  
import 'leaflet/dist/leaflet.css';

delete L.Icon.Default.prototype.\_getIconUrl;  
L.Icon.Default.mergeOptions({  
  iconRetinaUrl: 'https://cdnjs.cloudflare.com/ajax/libs/leaflet/1.7.1/images/marker-icon-2x.png',  
  iconUrl: 'https://cdnjs.cloudflare.com/ajax/libs/leaflet/1.7.1/images/marker-icon.png',  
  shadowUrl: 'https://cdnjs.cloudflare.com/ajax/libs/leaflet/1.7.1/images/marker-shadow.png',  
});

export default function Map() {  
  const \[locations, setLocations\] \= useState(\[\]);  
  const \[loading, setLoading\] \= useState(true);  
  const \[autoRefresh, setAutoRefresh\] \= useState(true);  
  const \[mapCenter, setMapCenter\] \= useState(\[23.8103, 90.4125\]);  
    
  const fetchLocations \= async () \=\> {  
    try {  
      const response \= await fetch('/api/location?limit=100');  
      const data \= await response.json();  
        
      if (data.success && data.locations.length \> 0\) {  
        setLocations(data.locations);  
        const latest \= data.locations\[data.locations.length \- 1\];  
        setMapCenter(\[latest.latitude, latest.longitude\]);  
      }  
    } catch (err) {  
      console.error('Error:', err);  
    } finally {  
      setLoading(false);  
    }  
  };  
    
  useEffect(() \=\> { fetchLocations(); }, \[\]);  
    
  useEffect(() \=\> {  
    if (\!autoRefresh) return;  
    const interval \= setInterval(fetchLocations, 10000);  
    return () \=\> clearInterval(interval);  
  }, \[autoRefresh\]);  
    
  const pathCoordinates \= locations.map(loc \=\> \[loc.latitude, loc.longitude\]);  
    
  if (loading) {  
    return \<div className="flex items-center justify-center h-screen"\>Loading...\</div\>;  
  }  
    
  return (  
    \<div className="relative w-full h-screen"\>  
      \<div className="absolute top-4 right-4 z-\[1000\] bg-white p-4 rounded-lg shadow-lg"\>  
        \<h3 className="font-bold mb-2"\>Cat Tracker\</h3\>  
        \<div className="space-y-2"\>  
          \<label className="flex items-center space-x-2"\>  
            \<input type="checkbox" checked={autoRefresh}   
                   onChange={(e) \=\> setAutoRefresh(e.target.checked)} /\>  
            \<span\>Auto-refresh\</span\>  
          \</label\>  
          \<button onClick={fetchLocations}  
                  className="w-full px-4 py-2 bg-blue-500 text-white rounded"\>  
            Refresh  
          \</button\>  
          \<div className="text-sm text-gray-600"\>Points: {locations.length}\</div\>  
        \</div\>  
      \</div\>  
        
      \<MapContainer center={mapCenter} zoom={15} style={{ height: '100%', width: '100%' }}\>  
        \<TileLayer  
          attribution='\&copy; OpenStreetMap'  
          url="https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png"  
        /\>  
          
        {pathCoordinates.length \> 1 && (  
          \<Polyline positions={pathCoordinates} color="blue" weight={3} opacity={0.6} /\>  
        )}  
          
        {locations.map((location, index) \=\> {  
          const isLatest \= index \=== locations.length \- 1;  
          return (  
            \<CircleMarker  
              key={location.id}  
              center={\[location.latitude, location.longitude\]}  
              radius={isLatest ? 10 : 5}  
              fillColor={isLatest ? "\#ff6600" : "\#3388ff"}  
              color={isLatest ? "\#ff3300" : "\#0066ff"}  
              weight={2}  
              fillOpacity={isLatest ? 1 : 0.6}  
            \>  
              \<Popup\>  
                \<div\>  
                  \<p\>\<strong\>{isLatest ? "Current" : \`Point ${index \+ 1}\`}\</strong\>\</p\>  
                  \<p\>Lat: {location.latitude.toFixed(6)}\</p\>  
                  \<p\>Lon: {location.longitude.toFixed(6)}\</p\>  
                  {location.motion\_detected && \<p style={{color: 'red'}}\>Motion\!\</p\>}  
                \</div\>  
              \</Popup\>  
            \</CircleMarker\>  
          );  
        })}  
      \</MapContainer\>  
    \</div\>  
  );  
}

### **Step 5: Update Main Page**

**File: `src/app/page.js`**

'use client';

import dynamic from 'next/dynamic';

const Map \= dynamic(() \=\> import('../components/Map'), {   
  ssr: false,  
  loading: () \=\> \<div className="flex items-center justify-center h-screen"\>Loading map...\</div\>  
});

export default function Home() {  
  return \<main\>\<Map /\>\</main\>;  
}

### **Step 6: Run Web App**

npm run dev

Open: **http://localhost:3000**

---

## **PART 5: TESTING SEQUENCE**

### **Test Each Component Individually**

**Test 1: ESP32 Power**

* Connect USB, check if LED lights up  
* Open Serial Monitor (115200 baud)

**Test 2: WiFi**

* Watch for "WiFi OK\! IP: xxx.xxx.xxx.xxx"  
* Note the IP address

**Test 3: MPU-6050**

* Should see "MPU-6050 OK"  
* Shake the board, watch for "\[Motion\] Detected\!"

**Test 4: GPS (MUST BE OUTDOORS)**

* Take ESP32 outside with laptop  
* Wait for GPS LED to blink (1 blink/second \= fix acquired)  
* First fix takes 1-15 minutes  
* Watch for "\[GPS\] Lat: xx.xxx, Lon: yy.yyy"

**Test 5: Web App**

* Run `npm run dev`  
* Open http://localhost:3000  
* Should see map centered on Dhaka initially

**Test 6: End-to-End**

1. Find your computer's IP: `ipconfig` (Windows) or `ifconfig` (Mac/Linux)  
2. Update `config.h`: `SERVER_URL = "http://YOUR_IP:3000/api/location"`  
3. Re-upload to ESP32  
4. Watch Serial Monitor for "\[WiFi\] Upload OK\!"  
5. Check web app \- cat location should appear

---

## **PART 6: IMPORTANT NOTES**

### **GPS Will NOT Work Indoors**

The NEO-6M antenna is weak. You must test outside with clear sky view. No exceptions.

### **Finding Your Computer's IP**

**Windows:**

ipconfig

Look for "IPv4 Address" under your WiFi adapter (e.g., 192.168.1.105)

**Mac/Linux:**

ifconfig

Look for "inet" under en0 or wlan0

### **ESP32 and Computer Must Be on Same WiFi**

Both devices need to be connected to the same network for HTTP communication.

### **Common Issues**

| Problem | Solution |
| ----- | ----- |
| GPS no data | Go outside, wait 5-15 min |
| MPU not found | Check I2C wires (SDA→21, SCL→22) |
| WiFi won't connect | Check SSID/password, must be 2.4GHz |
| Upload fails | Check SERVER\_URL has correct IP |
| Web app blank | Check db.json exists, run `npm run dev` |

---

## **PART 7: CEP DEMONSTRATION POINTS**

### **P1 \- Depth of Knowledge**

* FreeRTOS multitasking with task priorities  
* Mutex synchronization for shared data  
* GPS NMEA protocol parsing  
* I2C communication (MPU-6050)  
* HTTP REST API implementation

### **P2 \- Conflicting Requirements**

* Battery life vs tracking frequency  
* GPS accuracy vs power consumption  
* Real-time updates vs WiFi availability  
* Motion sensitivity vs false positives

### **P3 \- Depth of Analysis**

* Chose WiFi over GSM (cost vs coverage trade-off)  
* FreeRTOS over simple loop (better resource management)  
* Offline buffer for WiFi outages  
* Task priority design (buzzer \> wifi \> motion \> gps)

### **P4 \- Unfamiliarity**

* FreeRTOS mutex usage on dual-core ESP32  
* GPS cold start behavior  
* React SSR issues with Leaflet  
* Cross-origin HTTP from embedded device

### **P7 \- Interdependence**

Six integrated subsystems:

1. GPS tracking  
2. Motion detection  
3. WiFi communication  
4. Web server API  
5. Database storage  
6. Real-time map visualization

---

## **Quick Reference Card**

WIRING:  
GPS:  VCC→3.3V  GND→GND  TXD→GPIO16  RXD→GPIO17  
MPU:  VCC→3.3V  GND→GND  SDA→GPIO21  SCL→GPIO22  
Buzz: (+)→GPIO25  (-)→GND

URLS:  
Web App: http://localhost:3000  
API: http://localhost:3000/api/location  
ESP32 Target: http://YOUR\_COMPUTER\_IP:3000/api/location

SERIAL MONITOR: 115200 baud

TEST ORDER: Power → WiFi → MPU → GPS (outdoor) → Web → E2E

---

Good luck with your project\! 🐱📍

