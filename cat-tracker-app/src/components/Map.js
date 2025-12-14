'use client';

import { useEffect, useState } from 'react';
import { MapContainer, TileLayer, Marker, Popup, Polyline, CircleMarker } from 'react-leaflet';
import L from 'leaflet';
import 'leaflet/dist/leaflet.css';

// Fix Leaflet icon URLs
delete L.Icon.Default.prototype._getIconUrl;
L.Icon.Default.mergeOptions({
  iconRetinaUrl: 'https://cdnjs.cloudflare.com/ajax/libs/leaflet/1.7.1/images/marker-icon-2x.png',
  iconUrl: 'https://cdnjs.cloudflare.com/ajax/libs/leaflet/1.7.1/images/marker-icon.png',
  shadowUrl: 'https://cdnjs.cloudflare.com/ajax/libs/leaflet/1.7.1/images/marker-shadow.png',
});

export default function Map() {
  const [locations, setLocations] = useState([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState(null);
  const [autoRefresh, setAutoRefresh] = useState(true);
  const [mapCenter, setMapCenter] = useState([23.8103, 90.4125]); // Default: Dhaka
  const [metadata, setMetadata] = useState(null);
  const [showClearConfirm, setShowClearConfirm] = useState(false);
  const [buzzerStatus, setBuzzerStatus] = useState(null); // null, 'sending', 'sent', 'error'

  const fetchLocations = async () => {
    try {
      setError(null);
      const response = await fetch('/api/location?limit=100');
      const data = await response.json();

      if (data.success && data.locations.length > 0) {
        setLocations(data.locations);
        setMetadata(data.metadata);
        // Only update map center if we have GPS coordinates
        const latest = data.locations[data.locations.length - 1];
        if (latest.latitude && latest.longitude) {
          setMapCenter([latest.latitude, latest.longitude]);
        }
      } else {
        setLocations([]);
        setMetadata(data.metadata);
      }
    } catch (err) {
      console.error('Error fetching locations:', err);
      setError('Failed to fetch locations. Check your connection.');
    } finally {
      setLoading(false);
    }
  };

  const clearAllData = async () => {
    try {
      const response = await fetch('/api/location', { method: 'DELETE' });
      const data = await response.json();

      if (data.success) {
        setLocations([]);
        setMetadata({ lastUpdate: null, totalPoints: 0 });
        setShowClearConfirm(false);
        alert('All data cleared successfully!');
      }
    } catch (err) {
      console.error('Error clearing data:', err);
      alert('Failed to clear data.');
    }
  };

  const triggerBuzzer = async () => {
    try {
      setBuzzerStatus('sending');
      const response = await fetch('/api/command', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ command: 'buzzer' })
      });
      const data = await response.json();

      if (data.success) {
        setBuzzerStatus('sent');
        setTimeout(() => setBuzzerStatus(null), 3000); // Clear after 3 seconds
      } else {
        setBuzzerStatus('error');
        setTimeout(() => setBuzzerStatus(null), 3000);
      }
    } catch (err) {
      console.error('Error triggering buzzer:', err);
      setBuzzerStatus('error');
      setTimeout(() => setBuzzerStatus(null), 3000);
    }
  };

  useEffect(() => {
    fetchLocations();
  }, []);

  useEffect(() => {
    if (!autoRefresh) return;
    const interval = setInterval(fetchLocations, 10000); // 10 seconds
    return () => clearInterval(interval);
  }, [autoRefresh]);

  // Calculate stats
  const motionCount = locations.filter(loc => loc.motion_detected).length;
  const rotationCount = locations.filter(loc => {
    if (loc.gyro_x !== undefined) {
      const rotationMagnitude = Math.sqrt(loc.gyro_x**2 + loc.gyro_y**2 + loc.gyro_z**2);
      return rotationMagnitude > 1.0;
    }
    return false;
  }).length;
  const pathCoordinates = locations
    .filter(loc => loc.latitude && loc.longitude)
    .map(loc => [loc.latitude, loc.longitude]);

  // Format timestamp
  const formatTimestamp = (timestamp) => {
    if (!timestamp) return 'N/A';
    const date = new Date(timestamp);
    return date.toLocaleString('en-US', {
      month: 'short',
      day: 'numeric',
      hour: '2-digit',
      minute: '2-digit',
      second: '2-digit'
    });
  };

  // Calculate time ago
  const timeAgo = (timestamp) => {
    if (!timestamp) return 'Never';
    const now = new Date();
    const then = new Date(timestamp);
    const seconds = Math.floor((now - then) / 1000);

    if (seconds < 60) return `${seconds}s ago`;
    if (seconds < 3600) return `${Math.floor(seconds / 60)}m ago`;
    if (seconds < 86400) return `${Math.floor(seconds / 3600)}h ago`;
    return `${Math.floor(seconds / 86400)}d ago`;
  };

  if (loading) {
    return (
      <div className="flex items-center justify-center h-screen bg-gray-100">
        <div className="text-center">
          <div className="animate-spin rounded-full h-16 w-16 border-b-4 border-blue-500 mx-auto mb-4"></div>
          <p className="text-gray-600 text-lg">Loading map...</p>
        </div>
      </div>
    );
  }

  return (
    <div className="relative w-full h-screen">
      {/* Control Panel */}
      <div className="absolute top-4 right-4 z-[1000] bg-white p-4 rounded-lg shadow-lg max-w-xs">
        <h3 className="font-bold text-lg mb-3 text-gray-800">🐱 Cat Tracker</h3>

        {/* Stats */}
        <div className="space-y-2 mb-4 text-sm">
          <div className="flex justify-between">
            <span className="text-gray-600">Points:</span>
            <span className="font-semibold">{locations.length}</span>
          </div>
          <div className="flex justify-between">
            <span className="text-gray-600">Motion detected:</span>
            <span className="font-semibold text-orange-600">{motionCount}</span>
          </div>
          <div className="flex justify-between">
            <span className="text-gray-600">Rotation events:</span>
            <span className="font-semibold text-purple-600">{rotationCount}</span>
          </div>
          <div className="flex justify-between">
            <span className="text-gray-600">Last update:</span>
            <span className="font-semibold text-xs">
              {metadata?.lastUpdate ? timeAgo(metadata.lastUpdate) : 'Never'}
            </span>
          </div>
        </div>

        {/* Connection Status */}
        {error && (
          <div className="mb-3 p-2 bg-red-100 border border-red-400 text-red-700 rounded text-xs">
            {error}
          </div>
        )}

        {locations.length === 0 && !error && (
          <div className="mb-3 p-2 bg-yellow-100 border border-yellow-400 text-yellow-700 rounded text-xs">
            No data yet. Waiting for ESP32...
          </div>
        )}

        {/* Controls */}
        <div className="space-y-2">
          <label className="flex items-center space-x-2 cursor-pointer">
            <input
              type="checkbox"
              checked={autoRefresh}
              onChange={(e) => setAutoRefresh(e.target.checked)}
              className="w-4 h-4"
            />
            <span className="text-sm">Auto-refresh (10s)</span>
          </label>

          <button
            onClick={fetchLocations}
            className="w-full px-4 py-2 bg-blue-500 hover:bg-blue-600 text-white rounded transition-colors"
          >
            Refresh Now
          </button>

          {/* Find My Cat Buzzer Button */}
          <button
            onClick={triggerBuzzer}
            disabled={buzzerStatus === 'sending'}
            className={`w-full px-4 py-2 rounded transition-colors font-semibold ${
              buzzerStatus === 'sent'
                ? 'bg-green-500 text-white'
                : buzzerStatus === 'error'
                ? 'bg-red-500 text-white'
                : buzzerStatus === 'sending'
                ? 'bg-gray-400 text-white cursor-not-allowed'
                : 'bg-orange-500 hover:bg-orange-600 text-white'
            }`}
          >
            {buzzerStatus === 'sending' && '⏳ Sending...'}
            {buzzerStatus === 'sent' && '✅ Buzzer Activated!'}
            {buzzerStatus === 'error' && '❌ Failed'}
            {!buzzerStatus && '🔊 Find My Cat (Buzz)'}
          </button>

          {locations.length > 0 && (
            <>
              {!showClearConfirm ? (
                <button
                  onClick={() => setShowClearConfirm(true)}
                  className="w-full px-4 py-2 bg-red-500 hover:bg-red-600 text-white rounded transition-colors"
                >
                  Clear All Data
                </button>
              ) : (
                <div className="space-y-1">
                  <p className="text-xs text-red-600 font-semibold">Are you sure?</p>
                  <div className="flex gap-2">
                    <button
                      onClick={clearAllData}
                      className="flex-1 px-3 py-2 bg-red-600 hover:bg-red-700 text-white text-sm rounded"
                    >
                      Yes, Clear
                    </button>
                    <button
                      onClick={() => setShowClearConfirm(false)}
                      className="flex-1 px-3 py-2 bg-gray-300 hover:bg-gray-400 text-gray-800 text-sm rounded"
                    >
                      Cancel
                    </button>
                  </div>
                </div>
              )}
            </>
          )}
        </div>

        {/* Latest Location Info */}
        {locations.length > 0 && (() => {
          const latest = locations[locations.length - 1];
          return (
            <div className="mt-4 pt-3 border-t border-gray-200">
              <p className="text-xs font-semibold text-gray-600 mb-1">Latest Data:</p>
              {latest.latitude && latest.longitude ? (
                <>
                  <p className="text-xs text-gray-700">
                    Lat: {latest.latitude.toFixed(6)}
                  </p>
                  <p className="text-xs text-gray-700">
                    Lon: {latest.longitude.toFixed(6)}
                  </p>
                  {latest.speed !== undefined && (
                    <p className="text-xs text-gray-700">
                      Speed: {latest.speed.toFixed(1)} km/h
                    </p>
                  )}
                </>
              ) : (
                <p className="text-xs text-yellow-600">No GPS coordinates (motion data only)</p>
              )}
              {latest.motion_detected && (
                <p className="text-xs text-orange-600 font-semibold mt-1">🏃 Motion Detected!</p>
              )}
            </div>
          );
        })()}
      </div>

      {/* Map */}
      <MapContainer
        center={mapCenter}
        zoom={15}
        style={{ height: '100%', width: '100%' }}
      >
        <TileLayer
          attribution='&copy; <a href="https://www.openstreetmap.org/copyright">OpenStreetMap</a>'
          url="https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png"
        />

        {/* Path line */}
        {pathCoordinates.length > 1 && (
          <Polyline
            positions={pathCoordinates}
            color="blue"
            weight={3}
            opacity={0.6}
          />
        )}

        {/* Location markers - only show if GPS coordinates exist */}
        {(() => {
          const locationsWithGPS = locations.filter(loc => loc.latitude && loc.longitude);
          return locationsWithGPS.map((location, index) => {
            const isLatest = index === locationsWithGPS.length - 1;
            return (
              <CircleMarker
                key={location.id}
                center={[location.latitude, location.longitude]}
                radius={isLatest ? 10 : 5}
                fillColor={isLatest ? '#ff6600' : '#3388ff'}
                color={isLatest ? '#ff3300' : '#0066ff'}
                weight={2}
                fillOpacity={isLatest ? 1 : 0.6}
              >
                <Popup>
                  <div className="text-sm">
                    <p className="font-bold text-base mb-2">
                      {isLatest ? '📍 Current Position' : `Point ${index + 1}`}
                    </p>
                    <p><strong>Lat:</strong> {location.latitude.toFixed(6)}</p>
                    <p><strong>Lon:</strong> {location.longitude.toFixed(6)}</p>
                  {location.altitude !== undefined && (
                    <p><strong>Altitude:</strong> {location.altitude.toFixed(1)} m</p>
                  )}
                  {location.speed !== undefined && (
                    <p><strong>Speed:</strong> {location.speed.toFixed(1)} km/h</p>
                  )}
                  {location.motion_detected && (
                    <p className="text-orange-600 font-semibold mt-1">🏃 Motion Detected!</p>
                  )}
                  {location.accel_x !== undefined && (
                    <div className="mt-2 pt-2 border-t border-gray-200">
                      <p className="font-semibold text-xs">Accelerometer:</p>
                      <p className="text-xs">X: {location.accel_x.toFixed(2)} m/s²</p>
                      <p className="text-xs">Y: {location.accel_y.toFixed(2)} m/s²</p>
                      <p className="text-xs">Z: {location.accel_z.toFixed(2)} m/s²</p>
                    </div>
                  )}
                  {location.gyro_x !== undefined && (
                    <div className="mt-2 pt-2 border-t border-gray-200">
                      <p className="font-semibold text-xs">Gyroscope (rotation):</p>
                      <p className="text-xs">X: {location.gyro_x.toFixed(2)} rad/s</p>
                      <p className="text-xs">Y: {location.gyro_y.toFixed(2)} rad/s</p>
                      <p className="text-xs">Z: {location.gyro_z.toFixed(2)} rad/s</p>
                      {(() => {
                        const rotationMagnitude = Math.sqrt(
                          location.gyro_x**2 + location.gyro_y**2 + location.gyro_z**2
                        );
                        const isRotating = rotationMagnitude > 1.0;
                        return isRotating ? (
                          <p className="text-purple-600 font-semibold mt-1">🌀 Rotating!</p>
                        ) : null;
                      })()}
                    </div>
                  )}
                  {location.server_timestamp && (
                    <p className="text-xs text-gray-500 mt-2">
                      {formatTimestamp(location.server_timestamp)}
                    </p>
                  )}
                </div>
              </Popup>
            </CircleMarker>
          );
        });
        })()}
      </MapContainer>
    </div>
  );
}
