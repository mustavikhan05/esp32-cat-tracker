import { NextResponse } from 'next/server';

// In-memory storage for pending commands
// In a real app, you'd use Redis or a database
let pendingCommand = null;

// POST - Trigger a command from web app
export async function POST(request) {
  try {
    const body = await request.json();
    const { command } = body;

    if (command === 'buzzer') {
      pendingCommand = {
        command: 'buzzer',
        timestamp: Date.now()
      };

      console.log('[Command API] Buzzer command queued');

      return NextResponse.json({
        success: true,
        message: 'Buzzer command sent. ESP32 will trigger on next poll.'
      });
    }

    return NextResponse.json(
      { error: 'Invalid command' },
      { status: 400 }
    );

  } catch (error) {
    console.error('POST command error:', error);
    return NextResponse.json(
      { error: 'Failed to process command' },
      { status: 500 }
    );
  }
}

// GET - ESP32 polls for commands
export async function GET(request) {
  try {
    // Check if there's a pending command that hasn't expired (5 seconds)
    if (pendingCommand && Date.now() - pendingCommand.timestamp < 5000) {
      const cmd = pendingCommand;
      pendingCommand = null; // Clear after reading (one-time command)

      console.log('[Command API] Command delivered to ESP32:', cmd.command);

      return NextResponse.json({
        command: cmd.command
      });
    }

    // No pending command
    return NextResponse.json({
      command: null
    });

  } catch (error) {
    console.error('GET command error:', error);
    return NextResponse.json(
      { error: 'Failed to retrieve command' },
      { status: 500 }
    );
  }
}
