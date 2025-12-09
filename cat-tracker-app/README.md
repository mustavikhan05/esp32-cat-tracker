# 🐱 Cat Tracker Web App

Real-time GPS tracking web application for ESP32 Cat Collar IoT project.

## Features

- 🗺️ **Real-time Map Visualization** - See your cat's location on OpenStreetMap
- 📍 **Path Tracking** - View complete movement history with connected paths
- 🏃 **Motion Detection** - See when your cat is active
- 📊 **Live Stats** - Total points, motion events, and last update time
- 🔄 **Auto-refresh** - Updates every 10 seconds automatically
- 💾 **Data Management** - Clear all data for testing
- 📱 **Responsive UI** - Works on desktop and mobile

## Tech Stack

- **Next.js 16** - React framework with App Router
- **React Leaflet** - Interactive maps
- **Tailwind CSS** - Styling
- **File-based JSON** - Simple database (no external DB needed)

---

## 🚀 Quick Start

### 1. Install Dependencies

```bash
npm install
```

### 2. Run Development Server

```bash
npm run dev
```

### 3. Open in Browser

Navigate to: **http://localhost:3000**

You should see a map centered on Dhaka, Bangladesh (default location).

---

## 📡 Connecting ESP32

### Step 1: Find Your Computer's IP Address

#### On Windows:
```bash
ipconfig
```
Look for **"IPv4 Address"** under your WiFi adapter (e.g., `192.168.1.105`)

#### On Mac/Linux:
```bash
ifconfig
```
Look for **"inet"** under `en0` or `wlan0`

### Step 2: Update ESP32 Configuration

Open your ESP32 `config.h` file and update the server URL:

```cpp
// Replace XXX with your computer's IP address
const char* SERVER_URL = "http://192.168.1.XXX:3000/api/location";
```

### Step 3: Upload to ESP32

Upload the updated code to your ESP32 using Arduino IDE.

### Step 4: Verify Connection

1. Open Serial Monitor (115200 baud)
2. Look for `[WiFi] Upload OK! Code: 200`
3. Check the web app - location should appear on map

---

## 🔧 API Documentation

### Base URL
```
http://localhost:3000/api/location
```

### Endpoints

#### **POST** `/api/location`
Save new location data from ESP32

**Request Body:**
```json
{
  "latitude": 23.8103,
  "longitude": 90.4125,
  "altitude": 10.5,
  "speed": 2.3,
  "motion_detected": true,
  "accel_x": 0.15,
  "accel_y": -0.02,
  "accel_z": 9.81,
  "device_id": "cat_collar_001",
  "timestamp": 123456789
}
```

**Response:**
```json
{
  "success": true,
  "location": { /* saved data */ },
  "message": "Location saved successfully"
}
```

#### **GET** `/api/location?limit=100`
Retrieve recent locations

**Query Parameters:**
- `limit` (optional): Number of recent points to retrieve (default: 100)

**Response:**
```json
{
  "success": true,
  "count": 50,
  "total": 250,
  "metadata": {
    "lastUpdate": "2024-12-10T12:34:56.789Z",
    "totalPoints": 250
  },
  "locations": [ /* array of locations */ ]
}
```

#### **DELETE** `/api/location`
Clear all location data (for testing)

**Response:**
```json
{
  "success": true,
  "message": "All locations cleared successfully"
}
```

---

## 🧪 Testing Without ESP32

You can test the web app by manually sending data using `curl`:

```bash
curl -X POST http://localhost:3000/api/location \
  -H "Content-Type: application/json" \
  -d '{
    "latitude": 23.8103,
    "longitude": 90.4125,
    "altitude": 10,
    "speed": 0,
    "motion_detected": false,
    "device_id": "test"
  }'
```

Then refresh the web app to see the point appear on the map.

---

## 🐛 Troubleshooting

### Map doesn't load
- **Check console for errors** - Press F12 → Console
- **Ensure port 3000 is available** - Close other apps using port 3000
- **Try** `npm install` again

### No data from ESP32
| Problem | Solution |
|---------|----------|
| ESP32 shows "Upload failed" | Check `SERVER_URL` has correct IP address |
| ESP32 can't connect to WiFi | Ensure WiFi is 2.4GHz (not 5GHz) |
| Both on same network? | ESP32 and computer must use same WiFi |
| Firewall blocking? | Temporarily disable firewall or allow port 3000 |

### GPS not working
- **GPS ONLY works outdoors** with clear sky view
- Wait 5-15 minutes for first fix (cold start)
- Watch for GPS LED blinking (1 blink/sec = fix acquired)
- Never works indoors - NEO-6M has weak antenna

### Map shows wrong location
- Check if you're receiving real GPS data (not default coordinates)
- Verify ESP32 Serial Monitor shows valid GPS coordinates
- May take several minutes outdoors to get accurate fix

---

## 📁 Project Structure

```
cat-tracker-app/
├── src/
│   ├── app/
│   │   ├── api/
│   │   │   ├── location/
│   │   │   │   └── route.js          # API endpoints (POST, GET, DELETE)
│   │   │   └── db.json               # JSON database file
│   │   ├── globals.css               # Global styles + Tailwind
│   │   ├── layout.js                 # Root layout
│   │   └── page.js                   # Home page
│   └── components/
│       └── Map.js                    # Map component with controls
├── package.json
├── next.config.js
├── tailwind.config.js
└── README.md
```

---

## 🎯 Features Explained

### Auto-refresh
- Enabled by default, fetches new data every 10 seconds
- Toggle on/off using the checkbox
- Manual refresh button available

### Motion Detection
- Orange markers indicate motion was detected
- Counter shows total motion events
- Popup displays accelerometer data

### Path Visualization
- Blue line connects all location points
- Shows movement history
- Latest position highlighted in orange

### Clear All Data
- Useful for testing
- Requires confirmation to prevent accidental deletion
- Resets database to empty state

---

## 🔐 Security Notes

For a CEP project demo, this is fine. For production:

- Add authentication to API endpoints
- Use proper database (PostgreSQL, MongoDB)
- Implement rate limiting
- Add HTTPS
- Validate all inputs server-side

---

## 📊 Database Storage

Location data is stored in `src/app/api/db.json`:

- **Maximum**: 1000 location points (auto-trimmed)
- **Format**: JSON array with metadata
- **Persistence**: File-based (survives server restarts)

To manually view/edit:
```bash
cat src/app/api/db.json
```

---

## 🏗️ Build for Production

```bash
# Build optimized version
npm run build

# Start production server
npm start
```

---

## 📝 Notes

- **Same WiFi Required**: ESP32 and computer must be on same network
- **Local Only**: Won't work if computer sleeps or changes networks
- **GPS Latency**: First fix takes 1-15 minutes outdoors
- **Battery Life**: Sending data every 15 seconds drains battery quickly

---

## 🎓 CEP Demonstration Points

This project demonstrates:

### P1 - Depth of Knowledge
- REST API design and implementation
- Real-time data visualization
- Client-server communication
- State management in React
- File I/O and JSON handling

### P2 - Conflicting Requirements
- Real-time updates vs battery life
- Data persistence vs file size limits
- UI responsiveness vs data refresh rate

### P7 - Interdependence
- Hardware (ESP32) → WiFi → API → Database → Web UI
- All components must work together for system to function

---

## 📞 Support

If you encounter issues:

1. Check Serial Monitor output (ESP32 side)
2. Check browser console (F12)
3. Verify network connectivity
4. Test API manually with curl

---

## 📄 License

MIT License - Free to use for educational purposes

---

**Good luck with your CEP project! 🐱📍**
