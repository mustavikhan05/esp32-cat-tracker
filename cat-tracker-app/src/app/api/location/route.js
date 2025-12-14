import { NextResponse } from 'next/server';
import fs from 'fs';
import path from 'path';

const DB_PATH = path.join(process.cwd(), 'src/app/api/db.json');

function readDB() {
  try {
    const data = fs.readFileSync(DB_PATH, 'utf8');
    return JSON.parse(data);
  } catch (error) {
    console.error('Error reading database:', error);
    return {
      locations: [],
      metadata: {
        lastUpdate: null,
        totalPoints: 0
      }
    };
  }
}

function writeDB(data) {
  try {
    // Ensure directory exists
    const dir = path.dirname(DB_PATH);
    if (!fs.existsSync(dir)) {
      fs.mkdirSync(dir, { recursive: true });
    }

    // Write with proper formatting
    fs.writeFileSync(DB_PATH, JSON.stringify(data, null, 2), 'utf8');
    return true;
  } catch (error) {
    console.error('Error writing database:', error);
    return false;
  }
}

// POST - Save new location from ESP32
export async function POST(request) {
  try {
    const body = await request.json();
    console.log('Received data from ESP32:', body);

    // Accept data with or without GPS coordinates (motion data is valid without GPS)
    // Only require that we have some data (timestamp and device_id are always present)
    if (!body.timestamp || !body.device_id) {
      return NextResponse.json(
        { error: 'Missing required fields: timestamp and device_id' },
        { status: 400 }
      );
    }

    const db = readDB();

    // Create new location entry
    const newLocation = {
      ...body,
      server_timestamp: new Date().toISOString(),
      id: Date.now()
    };

    // Add to locations array
    db.locations.push(newLocation);

    // Keep only last 1000 points to prevent file from growing too large
    if (db.locations.length > 1000) {
      db.locations = db.locations.slice(-1000);
    }

    // Update metadata
    db.metadata = {
      lastUpdate: new Date().toISOString(),
      totalPoints: db.locations.length
    };

    // Write to file
    const writeSuccess = writeDB(db);

    if (!writeSuccess) {
      return NextResponse.json(
        { error: 'Failed to save data to database' },
        { status: 500 }
      );
    }

    return NextResponse.json({
      success: true,
      location: newLocation,
      message: 'Location saved successfully'
    });

  } catch (error) {
    console.error('POST error:', error);
    return NextResponse.json(
      { error: 'Failed to process request', details: error.message },
      { status: 500 }
    );
  }
}

// GET - Retrieve locations
export async function GET(request) {
  try {
    const db = readDB();
    const { searchParams } = new URL(request.url);
    const limit = parseInt(searchParams.get('limit') || '100');

    // Get last N locations
    const locations = db.locations.slice(-limit);

    return NextResponse.json({
      success: true,
      count: locations.length,
      total: db.locations.length,
      metadata: db.metadata,
      locations
    });

  } catch (error) {
    console.error('GET error:', error);
    return NextResponse.json(
      { error: 'Failed to retrieve data', details: error.message },
      { status: 500 }
    );
  }
}

// DELETE - Clear all locations (for testing)
export async function DELETE(request) {
  try {
    const db = {
      locations: [],
      metadata: {
        lastUpdate: new Date().toISOString(),
        totalPoints: 0
      }
    };

    const writeSuccess = writeDB(db);

    if (!writeSuccess) {
      return NextResponse.json(
        { error: 'Failed to clear database' },
        { status: 500 }
      );
    }

    return NextResponse.json({
      success: true,
      message: 'All locations cleared successfully'
    });

  } catch (error) {
    console.error('DELETE error:', error);
    return NextResponse.json(
      { error: 'Failed to clear data', details: error.message },
      { status: 500 }
    );
  }
}
