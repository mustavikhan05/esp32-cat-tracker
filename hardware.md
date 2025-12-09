# ESP32 Cat Collar IoT Project - Complete Guide

## YOUR EXACT COMPONENTS

| Item | Model | Quantity |
|------|-------|----------|
| Microcontroller | ESP32 ESP-32S 30P NodeMCU | 1 |
| GPS Module | U-Blox NEO-6M (GY-GPS6MV2) | 1 |
| Motion Sensor | GY-521 MPU-6050 | 1 |
| Buzzer | Active Buzzer 5V | 1 |
| Battery | 18650 2200mAh Li-ion | 1 |
| Battery Holder | 18650 1-Cell | 1 |
| Charger | TP4056 with Protection | 1 |
| Breadboard | Large (400+ tie points) | 1 |
| Wires | Male-to-Male | ~10 |
| Wires | Male-to-Female | 20 |
| USB Cable | Micro-B 30cm | 1 |

---

# PART 1: HARDWARE ASSEMBLY

## Step 1: Understand Your ESP32 Pins

Your ESP32 has pins labeled on both sides. Looking at it with **USB port facing down**:

**RIGHT SIDE (top to bottom):**
```
EN
VP
VN
D34
D35
D32
D33
D25    ← Buzzer goes here
D26
D27
D14
D12
D13
GND    ← Ground
VIN    ← Battery power (later)
```

**LEFT SIDE (top to bottom):**
```
3V3    ← Power for sensors
GND    ← Ground
D15
D2
D4
RX2    ← GPS TX connects here (GPIO 16)
TX2    ← GPS RX connects here (GPIO 17)
D5
D18
D19
D21    ← MPU SDA connects here
D22    ← MPU SCL connects here
D23
```

---

## Step 2: Place ESP32 on Breadboard

1. Take your large breadboard
2. Find the **center channel** (long gap in the middle)
3. Place ESP32 **straddling the center channel**
4. Push down firmly until it sits flat
5. USB port should face **outward** (toward edge of breadboard)
```
┌────────────────────────────────────────────┐
│ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ │
│ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ │
│ ○ ○ ○ ■ ■ ■ ■ ■ ■ ■ ■ ■ ■ ■ ■ ○ ○ ○ ○ ○ ○ │
│ ○ ○ ○ ■ ■ ■ ESP32 ■ ■ ■ ■ ■ ■ ○ ○ ○ ○ ○ ○ │
│ ○ ○ ○ ■ ■ ■ ■ ■ ■ ■ ■ ■ ■ ■ ■ ○ ○ ○ ○ ○ ○ │
│──────────── CENTER CHANNEL ─────────────────│
│ ○ ○ ○ ■ ■ ■ ■ ■ ■ ■ ■ ■ ■ ■ ■ ○ ○ ○ ○ ○ ○ │
│ ○ ○ ○ ■ ■ ■ ■ ■ ■ ■ ■ ■ ■ ■ ■ ○ ○ ○ ○ ○ ○ │
│ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ ○ │
│                              [USB PORT]     │
└────────────────────────────────────────────┘
```

**You should have 2-3 columns of holes on each side of the ESP32** for connecting wires.

---

## Step 3: Prepare GPS Module (NEO-6M)

Your GPS module has **two parts**:
1. Blue board (GY-GPS6MV2)
2. Ceramic antenna (beige square with wire)

### Step 3a: Connect antenna to board
1. Find the small gold connector on the antenna wire
2. Find the small gold port on the blue board
3. Push them together until it **clicks**
4. Push hard - it needs force

### Step 3b: Insert pins into GPS board
1. Take one **straight pin strip**
2. Break off **4 pins** (for VCC, RX, TX, GND side)
3. Push **short end** through holes from bottom of board
4. **Long end** points down (goes into breadboard)
```
        GPS Board (side view)
       ┌─────────────┐
       │  [GPS CHIP] │
       │ VCC RX TX GND
       └──┬──┬──┬──┬─┘
          │  │  │  │   ← Long pins pointing down
```

### Step 3c: Place GPS in breadboard
1. Push GPS module into breadboard
2. Place it **away from ESP32** (different area of breadboard)
3. Make sure each pin is in a **different row**

---

## Step 4: Prepare MPU-6050 Motion Sensor

### Step 4a: Insert pins into MPU board
1. Take the other **straight pin strip** (8 pins)
2. Push **short end** through holes from bottom
3. **Long end** points down

### Step 4b: Place MPU in breadboard
1. Push MPU-6050 into breadboard
2. Place it **near the GPS** but in different rows
3. Make sure each pin is in a **different row**

Your breadboard should now look like:
```
┌─────────────────────────────────────────────────┐
│                                                 │
│   [GPS MODULE]        [MPU-6050]               │
│   With antenna        Small blue board          │
│                                                 │
│           [ESP32 - CENTER]                      │
│                                                 │
│                              [USB PORT→]        │
└─────────────────────────────────────────────────┘
```

---

## Step 5: Wire the GPS Module

**You need 4 wires for GPS.**

Use **male-to-male wires** for these connections:

| Wire | From (GPS row) | To (ESP32 row) |
|------|----------------|----------------|
| 1 | VCC row | 3V3 row |
| 2 | GND row | GND row (left side) |
| 3 | TX row | RX2 row |
| 4 | RX row | TX2 row |

### How to connect:
1. Find which breadboard row the GPS VCC pin is in
2. Find which breadboard row the ESP32 3V3 pin is in
3. Plug one end of male-to-male wire into GPS VCC row
4. Plug other end into ESP32 3V3 row
5. Repeat for other 3 wires

**IMPORTANT:** GPS TX connects to ESP32 RX2, and GPS RX connects to ESP32 TX2. They cross over!

---

## Step 6: Wire the MPU-6050 Motion Sensor

**You need 4 wires for MPU.**

| Wire | From (MPU row) | To (ESP32 row) |
|------|----------------|----------------|
| 1 | VCC row | 3V3 row (same as GPS VCC) |
| 2 | GND row | GND row (same as GPS GND) |
| 3 | SCL row | D22 row |
| 4 | SDA row | D21 row |

### Sharing power rows:
- MPU VCC wire can go to the **same breadboard row** as GPS VCC wire (they share 3V3 power)
- MPU GND wire can go to the **same breadboard row** as GPS GND wire (they share ground)

---

## Step 7: Wire the Buzzer

Your buzzer has **2 legs**:
- Longer leg = **positive (+)**
- Shorter leg = **negative (-)**

**You need 2 wires for buzzer.**

| Wire | From | To |
|------|------|-----|
| 1 | Buzzer (+) long leg | D25 row on ESP32 |
| 2 | Buzzer (-) short leg | GND row on ESP32 |

### How to connect:
1. Push buzzer legs into breadboard (two different rows)
2. Use male-to-male wire from buzzer (+) row to ESP32 D25 row
3. Use male-to-male wire from buzzer (-) row to ESP32 GND row

---

## Step 8: Complete Wiring Checklist

**GPS (4 wires):**
- [ ] GPS VCC → ESP32 3V3
- [ ] GPS GND → ESP32 GND
- [ ] GPS TX → ESP32 RX2 (GPIO 16)
- [ ] GPS RX → ESP32 TX2 (GPIO 17)

**MPU-6050 (4 wires):**
- [ ] MPU VCC → ESP32 3V3
- [ ] MPU GND → ESP32 GND
- [ ] MPU SCL → ESP32 D22
- [ ] MPU SDA → ESP32 D21

**Buzzer (2 wires):**
- [ ] Buzzer (+) → ESP32 D25
- [ ] Buzzer (-) → ESP32 GND

**Total: 10 wires**

---

## Step 9: Visual Wiring Diagram
```
                    ┌─────────────────┐
                    │   GPS MODULE    │
                    │  ┌───────────┐  │
                    │  │  ANTENNA  │  │
                    │  └───────────┘  │
                    │ VCC RX TX GND   │
                    └──┬──┬──┬──┬────┘
                       │  │  │  │
         ┌─────────────┘  │  │  └─────────────┐
         │    ┌───────────┘  └───────────┐    │
         │    │                          │    │
         ▼    ▼                          ▼    ▼
┌────────────────────────────────────────────────────┐
│ ESP32                                              │
│                                                    │
│ LEFT SIDE:              RIGHT SIDE:                │
│ 3V3 ←─── GPS VCC        D25 ←─── Buzzer (+)       │
│         MPU VCC                                    │
│ GND ←─── GPS GND        GND ←─── Buzzer (-)       │
│         MPU GND                                    │
│ RX2 ←─── GPS TX                                    │
│ TX2 ←─── GPS RX                                    │
│ D21 ←─── MPU SDA                                   │
│ D22 ←─── MPU SCL                                   │
│                                                    │
│                    [USB PORT]                      │
└────────────────────────────────────────────────────┘
                       │  │
         ┌─────────────┘  └─────────────┐
         │                              │
         ▼                              ▼
┌─────────────────┐            ┌─────────────────┐
│   MPU-6050      │            │    BUZZER       │
│ VCC GND SCL SDA │            │    (+) (-)      │
└─────────────────┘            └─────────────────┘
```

---

## Step 10: Double-Check Before Power

**DO NOT PLUG IN USB YET!**

Check these:
1. [ ] No wires touching each other where they shouldn't
2. [ ] 3V3 is NOT connected to GND (this would fry the board)
3. [ ] GPS TX → RX2, GPS RX → TX2 (crossed over)
4. [ ] Buzzer polarity correct (+ to D25, - to GND)
5. [ ] All connections secure

---

## Step 11: Connect to Mac

1. Plug **USB Micro-B cable** into ESP32
2. Plug other end into your **USB-C hub**
3. Plug hub into **Mac**

**What should happen:**
- ESP32 red LED lights up = power OK
- Mac might make USB sound

---

## Step 12: Check Serial Port

1. Open **Terminal** on Mac
2. Type: `ls /dev/cu.*`
3. Look for something like:
   - `/dev/cu.usbserial-0001`
   - `/dev/cu.SLAB_USBtoUART`

If you don't see it:
- Try different USB port
- Try different cable
- Install CP2102 driver (google "CP2102 Mac driver")

---

# PART 2: SOFTWARE SETUP

## Step 1: Arduino IDE (Already Done)

You already have:
- [x] Arduino IDE installed
- [x] ESP32 board package installed
- [x] Libraries installed (TinyGPSPlus, Adafruit MPU6050, Adafruit Unified Sensor, ArduinoJson)
- [x] Code ready (cat_collar_tracker.ino + config.h)

---

## Step 2: Update config.h

Open your `config.h` file and update these lines:

### Your WiFi name and password:
```cpp
const char* WIFI_SSID = "YOUR_ACTUAL_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_ACTUAL_PASSWORD";
```

### Your Mac's IP address:

First, find your Mac's IP:
1. Open **Terminal**
2. Type: `ipconfig getifaddr en0`
3. You'll see something like: `192.168.1.105`

Then update config.h:
```cpp
const char* SERVER_URL = "http://192.168.1.105:3000/api/location";
```

(Replace 192.168.1.105 with YOUR actual IP)

---

## Step 3: Select Board and Port in Arduino IDE

1. **Tools → Board → esp32 → ESP32 Dev Module**
2. **Tools → Port → Select your port** (the one from Step 12)

---

## Step 4: Upload Code

1. Click **Upload button** (right arrow icon)
2. Watch the output window
3. When it says "Connecting...", you might need to:
   - Hold the **BOOT** button on ESP32
   - Release when upload starts
4. Wait for "Done uploading"

---

## Step 5: Open Serial Monitor

1. **Tools → Serial Monitor**
2. Set baud rate to **115200** (bottom right dropdown)
3. Press **EN** button on ESP32 to restart

**You should see:**
```
================================
ESP32 Cat Collar Tracker
================================

[INIT] GPS...
[INIT] GPS OK
[INIT] MPU-6050...
[INIT] MPU-6050 OK
[INIT] WiFi...
..........
[INIT] WiFi OK! IP: 192.168.1.XXX

================================
System Ready!
================================
```

---

# PART 3: WEB APP SETUP

## Step 1: Install Node.js (if not installed)

1. Open **Terminal**
2. Type: `node --version`
3. If you see a version number, skip to Step 2
4. If not, download from: https://nodejs.org/

---

## Step 2: Create Next.js Project

In Terminal:
```bash
cd ~/Documents
npx create-next-app@latest cat-tracker-app
```

Answer the prompts:
- TypeScript: **No**
- ESLint: **Yes**
- Tailwind CSS: **Yes**
- src/ directory: **Yes**
- App Router: **Yes**
- customize import alias: **No**

Then:
```bash
cd cat-tracker-app
npm install react-leaflet leaflet
```

---

## Step 3: Create Database File
```bash
mkdir -p src/app/api
touch src/app/api/db.json
```

Open `src/app/api/db.json` and paste:
```json
{
  "locations": []
}
```

---

## Step 4: Create API Route

Create file: `src/app/api/location/route.js`
```bash
mkdir -p src/app/api/location
touch src/app/api/location/route.js
```

Open `src/app/api/location/route.js` and paste:
```javascript
import { NextResponse } from 'next/server';
import fs from 'fs';
import path from 'path';

const DB_PATH = path.join(process.cwd(), 'src/app/api/db.json');

function readDB() {
  try {
    const data = fs.readFileSync(DB_PATH, 'utf8');
    return JSON.parse(data);
  } catch (error) {
    return { locations: [] };
  }
}

function writeDB(data) {
  fs.writeFileSync(DB_PATH, JSON.stringify(data, null, 2));
}

export async function POST(request) {
  try {
    const body = await request.json();
    console.log('Received:', body);
    
    if (!body.latitude || !body.longitude) {
      return NextResponse.json({ error: 'Missing coordinates' }, { status: 400 });
    }
    
    const db = readDB();
    const newLocation = {
      ...body,
      server_timestamp: new Date().toISOString(),
      id: Date.now()
    };
    
    db.locations.push(newLocation);
    if (db.locations.length > 1000) {
      db.locations = db.locations.slice(-1000);
    }
    
    writeDB(db);
    
    return NextResponse.json({ success: true, location: newLocation });
  } catch (error) {
    return NextResponse.json({ error: 'Failed to save' }, { status: 500 });
  }
}

export async function GET(request) {
  try {
    const db = readDB();
    const { searchParams } = new URL(request.url);
    const limit = parseInt(searchParams.get('limit') || '100');
    
    const locations = db.locations.slice(-limit);
    
    return NextResponse.json({ success: true, count: locations.length, locations });
  } catch (error) {
    return NextResponse.json({ error: 'Failed to read' }, { status: 500 });
  }
}
```

---

## Step 5: Create Map Component

Create file: `src/components/Map.js`
```bash
mkdir -p src/components
touch src/components/Map.js
```

Open `src/components/Map.js` and paste:
```javascript
'use client';

import { useEffect, useState } from 'react';
import { MapContainer, TileLayer, CircleMarker, Polyline, Popup } from 'react-leaflet';
import L from 'leaflet';
import 'leaflet/dist/leaflet.css';

delete L.Icon.Default.prototype._getIconUrl;
L.Icon.Default.mergeOptions({
  iconRetinaUrl: 'https://cdnjs.cloudflare.com/ajax/libs/leaflet/1.7.1/images/marker-icon-2x.png',
  iconUrl: 'https://cdnjs.cloudflare.com/ajax/libs/leaflet/1.7.1/images/marker-icon.png',
  shadowUrl: 'https://cdnjs.cloudflare.com/ajax/libs/leaflet/1.7.1/images/marker-shadow.png',
});

export default function Map() {
  const [locations, setLocations] = useState([]);
  const [loading, setLoading] = useState(true);
  const [autoRefresh, setAutoRefresh] = useState(true);
  const [mapCenter, setMapCenter] = useState([23.8103, 90.4125]);
  
  const fetchLocations = async () => {
    try {
      const response = await fetch('/api/location?limit=100');
      const data = await response.json();
      
      if (data.success && data.locations.length > 0) {
        setLocations(data.locations);
        const latest = data.locations[data.locations.length - 1];
        setMapCenter([latest.latitude, latest.longitude]);
      }
    } catch (err) {
      console.error('Error:', err);
    } finally {
      setLoading(false);
    }
  };
  
  useEffect(() => { fetchLocations(); }, []);
  
  useEffect(() => {
    if (!autoRefresh) return;
    const interval = setInterval(fetchLocations, 10000);
    return () => clearInterval(interval);
  }, [autoRefresh]);
  
  const pathCoordinates = locations.map(loc => [loc.latitude, loc.longitude]);
  
  if (loading) {
    return <div className="flex items-center justify-center h-screen">Loading...</div>;
  }
  
  return (
    <div className="relative w-full h-screen">
      <div className="absolute top-4 right-4 z-[1000] bg-white p-4 rounded-lg shadow-lg">
        <h3 className="font-bold mb-2">Cat Tracker</h3>
        <div className="space-y-2">
          <label className="flex items-center space-x-2">
            <input type="checkbox" checked={autoRefresh} 
                   onChange={(e) => setAutoRefresh(e.target.checked)} />
            <span>Auto-refresh</span>
          </label>
          <button onClick={fetchLocations}
                  className="w-full px-4 py-2 bg-blue-500 text-white rounded">
            Refresh
          </button>
          <div className="text-sm text-gray-600">Points: {locations.length}</div>
        </div>
      </div>
      
      <MapContainer center={mapCenter} zoom={15} style={{ height: '100%', width: '100%' }}>
        <TileLayer
          attribution='&copy; OpenStreetMap'
          url="https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png"
        />
        
        {pathCoordinates.length > 1 && (
          <Polyline positions={pathCoordinates} color="blue" weight={3} opacity={0.6} />
        )}
        
        {locations.map((location, index) => {
          const isLatest = index === locations.length - 1;
          return (
            <CircleMarker
              key={location.id}
              center={[location.latitude, location.longitude]}
              radius={isLatest ? 10 : 5}
              fillColor={isLatest ? "#ff6600" : "#3388ff"}
              color={isLatest ? "#ff3300" : "#0066ff"}
              weight={2}
              fillOpacity={isLatest ? 1 : 0.6}
            >
              <Popup>
                <div>
                  <p><strong>{isLatest ? "Current" : `Point ${index + 1}`}</strong></p>
                  <p>Lat: {location.latitude.toFixed(6)}</p>
                  <p>Lon: {location.longitude.toFixed(6)}</p>
                  {location.motion_detected && <p style={{color: 'red'}}>Motion detected!</p>}
                </div>
              </Popup>
            </CircleMarker>
          );
        })}
      </MapContainer>
    </div>
  );
}
```

---

## Step 6: Update Main Page

Open `src/app/page.js` and replace everything with:
```javascript
'use client';

import dynamic from 'next/dynamic';

const Map = dynamic(() => import('../components/Map'), { 
  ssr: false,
  loading: () => <div className="flex items-center justify-center h-screen">Loading map...</div>
});

export default function Home() {
  return <main><Map /></main>;
}
```

---

## Step 7: Run the Web App

In Terminal:
```bash
cd ~/Documents/cat-tracker-app
npm run dev
```

Open browser: **http://localhost:3000**

You should see a map centered on Dhaka.

---

# PART 4: TESTING

## Test 1: Check Serial Monitor

With ESP32 connected and code uploaded:
1. Open Arduino IDE Serial Monitor
2. Baud rate: 115200
3. Press EN button on ESP32

**Expected output:**
```
================================
ESP32 Cat Collar Tracker
================================

[INIT] GPS...
[INIT] GPS OK
[INIT] MPU-6050...
[INIT] MPU-6050 OK
[INIT] WiFi...
[INIT] WiFi OK! IP: 192.168.1.XXX

[GPS Task] Started
[Motion Task] Started
[WiFi Task] Started

================================
System Ready!
================================
```

---

## Test 2: Check MPU-6050

1. Shake the ESP32/breadboard
2. Watch Serial Monitor
3. You should see: `[Motion] Detected! X.XX m/s²`

---

## Test 3: Check GPS (MUST BE OUTDOORS)

**GPS will NOT work indoors!**

1. Take your setup outside (or near a window with clear sky view)
2. Wait 5-15 minutes for first fix
3. Watch the GPS module LED:
   - Not blinking = searching
   - Blinking 1/sec = GPS fix acquired
4. Serial Monitor should show: `[GPS] Lat: XX.XXXXX, Lon: XX.XXXXX`

---

## Test 4: Check Web App Data

1. Make sure web app is running (`npm run dev`)
2. Make sure ESP32 is connected and has GPS fix
3. Open http://localhost:3000
4. Watch for location points appearing on map

---

# PART 5: TROUBLESHOOTING

## Problem: "MPU6050 not found!"

**Check:**
- MPU SDA wire → ESP32 D21
- MPU SCL wire → ESP32 D22
- MPU VCC → 3V3
- MPU GND → GND

---

## Problem: WiFi won't connect

**Check:**
- WiFi name spelled exactly right (case sensitive)
- Password correct
- WiFi is 2.4GHz (ESP32 doesn't support 5GHz)

---

## Problem: GPS shows no data

**Solutions:**
- Go outside with clear sky view
- Wait 5-15 minutes
- Check GPS TX → ESP32 RX2, GPS RX → ESP32 TX2

---

## Problem: Web app shows no data

**Check:**
- ESP32 has GPS fix (see Serial Monitor)
- SERVER_URL in config.h has correct IP
- Web app is running (`npm run dev`)
- ESP32 and Mac on same WiFi network

---

## Problem: Can't upload code

**Try:**
- Hold BOOT button while clicking Upload
- Release when upload starts
- Try different USB cable
- Try different USB port

---

# QUICK REFERENCE

## Wiring Summary
```
GPS VCC  → 3V3
GPS GND  → GND
GPS TX   → RX2 (GPIO 16)
GPS RX   → TX2 (GPIO 17)

MPU VCC  → 3V3
MPU GND  → GND
MPU SCL  → D22
MPU SDA  → D21

Buzzer + → D25
Buzzer - → GND
```

## Important URLs
```
Web App:    http://localhost:3000
API:        http://localhost:3000/api/location
```

## Serial Monitor
```
Baud Rate: 115200
```

## Test Order
```
1. Power (red LED on)
2. Serial Monitor output
3. WiFi connection
4. MPU-6050 (shake test)
5. GPS (outdoor test)
6. Web app data
```

---

# CEP DEMONSTRATION POINTS

## P1 - Depth of Knowledge
- FreeRTOS multitasking with priorities
- Mutex synchronization for shared data
- GPS NMEA protocol parsing
- I2C communication (MPU-6050)
- HTTP REST API

## P2 - Conflicting Requirements
- Battery life vs tracking frequency
- GPS accuracy vs power consumption
- Real-time updates vs WiFi range

## P3 - Depth of Analysis
- Chose WiFi over GSM (cost)
- FreeRTOS over simple loop (efficiency)
- Offline buffer for connectivity gaps

## P4 - Unfamiliarity
- FreeRTOS mutex on dual-core ESP32
- GPS cold start behavior
- React SSR issues with Leaflet

## P7 - Interdependence
Six connected subsystems:
1. GPS tracking
2. Motion detection
3. WiFi communication
4. Web server API
5. Database storage
6. Map visualization

---

**Good luck! 🐱📍**