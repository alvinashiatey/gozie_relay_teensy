# Proximity-Triggered MIDI Solenoid Controller for Teensy 4.1

A production-ready proximity-triggered MIDI file player that controls solenoids based on MIDI track data when an ultrasonic sensor detects movement within a specified distance.

## Features

- **Proximity Triggering**: Ultrasonic sensor triggers MIDI playback when objects come within range
- **Solenoid Control**: Controls up to 3 solenoids via relay pins based on MIDI track data
- **MIDI Track Mapping**: Each MIDI track controls a specific solenoid (Track 0→Solenoid 1, Track 1→Solenoid 2, Track 2→Solenoid 3)
- **SD Card Support**: Automatically loads and plays MIDI files from SD card
- **MIDI Output**: Hardware MIDI output via Serial1 (31.25 kbaud)
- **Smart Timing**: Configurable solenoid pulse duration and trigger cooldown
- **Debug Mode**: Configurable debug output for development
- **Error Handling**: Robust error handling and recovery
- **Production Ready**: Clean, well-documented code with proper separation of concerns

## Hardware Requirements

- Teensy 4.1 microcontroller
- SD Card with MIDI files (.mid format)
- HC-SR04 Ultrasonic Distance Sensor
- 3x Relay modules for solenoid control
- 3x Solenoids or other actuators
- Optional: Audio shield for enhanced audio capabilities
- Optional: MIDI output circuit for hardware MIDI devices

## Wiring Connections

- **Ultrasonic Sensor**: Trig Pin 14, Echo Pin 15
- **Solenoid Relays**: Pins 2, 3, 4
- **SD Card**: Built-in SD card slot on Teensy 4.1
- **MIDI Output**: Serial1 (Pins 0/1)

## File Structure

```
src/
├── main.cpp        # Main application code
├── config.h        # Configuration constants
├── MD_MIDIFile.h   # MIDI file library header
├── MD_MIDIFile.cpp # MIDI file library implementation
└── MD_MIDIHelper.* # MIDI helper functions
```

## Configuration

Edit `src/config.h` to customize:

- **USE_MIDI**: Set to 1 for MIDI output, 0 for debug mode
- **DESIRED_DISTANCE_INCHES**: Trigger distance for proximity sensor (default: 36.0)
- **TRIGGER_COOLDOWN_MS**: Cooldown period between triggers (default: 5000ms)
- **SOLENOID_PULSE_DURATION_MS**: How long solenoids stay active (default: 100ms)
- **AUDIO_MEMORY_BLOCKS**: Audio buffer size (default: 50)
- **MIDI_BAUD_RATE**: MIDI communication speed (standard: 31250)

## MIDI Track to Solenoid Mapping

The system maps MIDI tracks to solenoids as follows:

- **Track 0** → **Solenoid 1** (Relay Pin 2)
- **Track 1** → **Solenoid 2** (Relay Pin 3)
- **Track 2** → **Solenoid 3** (Relay Pin 4)

When a Note On event occurs in a MIDI track, the corresponding solenoid will be activated for the configured pulse duration.

## Usage

1. **Prepare Hardware**:

   - Wire ultrasonic sensor (Trig→Pin 14, Echo→Pin 13)
   - Connect relay modules to pins 2, 3, 4
   - Connect solenoids to relay outputs
   - Insert SD card with MIDI files

2. **Prepare SD Card**:

   - Format SD card as FAT32
   - Copy MIDI files (.mid) to root directory
   - Update `TUNE_LIST[]` in main.cpp with your file names
   - Ensure MIDI files have separate tracks for each solenoid

3. **Upload and Run**:
   - Compile and upload using PlatformIO
   - Open serial monitor to see debug output
   - Position objects within trigger distance to start playback
   - Solenoids will activate based on MIDI track data

## Operation Sequence

1. **Idle State**: System monitors proximity sensor every 100ms
2. **Trigger Detection**: When object comes within range, proximity flag is set
3. **Song Loading**: Next MIDI file is loaded from the playlist
4. **Playback**: MIDI events trigger solenoids according to track mapping
5. **Cooldown**: After song ends, system waits before allowing next trigger

## MIDI Output

The player outputs standard MIDI messages via Serial1:

- Note On/Off events
- Control Changes
- Program Changes
- All Sound Off between songs

## Debug Mode

Set `USE_MIDI 0` in config.h for debug output showing:

- MIDI events with timestamps
- File loading status
- SD card contents
- System exclusive messages (limited output)

## Error Recovery

The system handles common errors gracefully:

- SD card initialization failures (retry with delay)
- MIDI file load errors (skip to next file)
- Missing files (continues with available files)
- Corrupted MIDI data (recovers and continues)

## Dependencies

- MD_MIDIFile library (included)
- Teensy Audio library
- SD library (built-in)
- Wire library (built-in)

## Performance

- Optimized for real-time MIDI playback
- Minimal memory footprint
- Non-blocking operation
- Efficient file I/O

## License

This project builds upon the MD_MIDIFile library and follows its licensing terms.
