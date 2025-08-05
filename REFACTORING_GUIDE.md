# MIDI Note-Triggered Relay Control Refactoring Guide

## Overview

This guide outlines the steps to refactor your current MIDI player system from **relay-triggered file selection** to **note-triggered relay control** within a single MIDI file.

### Current System

- Physical relays trigger specific MIDI files (e.g., Relay 1 → knocking.mid)
- Each relay input pin corresponds to a different MIDI file
- MIDI tracks control relay outputs during playback

### Target System

- Single MIDI file plays continuously or on trigger
- Specific MIDI notes trigger relay outputs (e.g., C4 → RELAY_PIN_1, A3 → RELAY_PIN_2, G1 → RELAY_PIN_3)
- Physical relay inputs become simple start/stop triggers

## Refactoring Steps

### Step 1: Update Configuration (`config.h`)

#### 1.1 Replace File-Based Configuration with Note-Based Configuration

**Remove these sections:**

```cpp
// MIDI File Configuration
#define MAX_MIDI_FILES 8
#define MIDI_FILE_1 "knocking.mid"
#define MIDI_FILE_2 "knocking2.mid"
// ... etc

// Relay Pin to MIDI File Mapping
#define RELAY_MAPPINGS {                          \
    {RELAY_PIN_1, 0, "Relay 1 -> knocking.mid"},  \
    {RELAY_PIN_2, 1, "Relay 2 -> knocking2.mid"}, \
    {RELAY_PIN_3, 2, "Relay 3 -> knocking3.mid"}}

// MIDI File List
#define MIDI_FILE_LIST {                                \
    MIDI_FILE_1, MIDI_FILE_2, MIDI_FILE_3, MIDI_FILE_4, \
    MIDI_FILE_5, MIDI_FILE_6, MIDI_FILE_7, MIDI_FILE_8}
```

**Add these new sections:**

```cpp
// Single MIDI File Configuration
#define MASTER_MIDI_FILE "knocking4.mid"

// MIDI Note to Relay Pin Mapping
typedef struct
{
    uint8_t note;           // MIDI note number (0-127)
    uint8_t relayPin;       // Physical relay output pin
    uint8_t channel;        // MIDI channel (0-15, optional filtering)
    const char *description; // Human-readable description
} NoteToRelayMapping;

#define NUM_NOTE_MAPPINGS 3
#define NOTE_TO_RELAY_MAPPINGS {                                    \
    {60, RELAY_PIN_1, 0, "C4 (MIDI 60) -> Relay Pin 1"},          \
    {57, RELAY_PIN_2, 0, "A3 (MIDI 57) -> Relay Pin 2"},          \
    {31, RELAY_PIN_3, 0, "G1 (MIDI 31) -> Relay Pin 3"}}

// MIDI Note Helper Definitions
#define MIDI_NOTE_C4  60  // Middle C
#define MIDI_NOTE_A3  57  // A below middle C
#define MIDI_NOTE_G1  31  // Low G

// Trigger Mode Configuration
typedef enum {
    TRIGGER_MODE_PROXIMITY,     // Proximity sensor starts/stops playback
    TRIGGER_MODE_RELAY_START,   // Any relay input starts playback
    TRIGGER_MODE_CONTINUOUS     // Continuous playback, relays just control notes
} TriggerMode;

#define DEFAULT_TRIGGER_MODE TRIGGER_MODE_PROXIMITY
```

#### 1.2 Update Relay Input Configuration

```cpp
// Relay Input Configuration (now used for start/stop triggers)
#define RELAY_PIN_1 2 // Input pin for start/stop trigger 1
#define RELAY_PIN_2 3 // Input pin for start/stop trigger 2
#define RELAY_PIN_3 4 // Input pin for start/stop trigger 3

// New: Any relay can trigger playback start
#define RELAY_TRIGGER_ANY true  // true = any relay starts playback, false = specific relay mapping
```

### Step 2: Update Relay Controller (`relay_controller.h` and `relay_controller.cpp`)

#### 2.1 Header File Changes (`relay_controller.h`)

**Replace RelayMapping structure:**

```cpp
// Remove old RelayMapping, replace with:
#include "config.h" // For NoteToRelayMapping

class RelayController
{
private:
    // Replace relay-to-file mappings with note-to-relay mappings
    NoteToRelayMapping noteToRelayMappings[NUM_NOTE_MAPPINGS];

    // Keep existing relay input state tracking
    uint8_t relayInputStates[NUM_RELAY_MAPPINGS];
    uint32_t lastDebounceTime[NUM_RELAY_MAPPINGS];

    // Keep existing pulse control
    PulseState relayPinStates[NUM_RELAYS];
    uint32_t relayTimers[NUM_RELAYS];
    uint32_t lastRelayActivation;
    const uint8_t relayPins[NUM_RELAYS] = {RELAY_PIN_1, RELAY_PIN_2, RELAY_PIN_3};

    void loadNoteToRelayConfiguration();
    // ... keep existing private methods

public:
    RelayController();
    void initialize();
    void update();

    // Updated methods
    bool checkForStartTrigger();        // Returns true if any relay triggered (replaces file selection)
    void controlFromMIDINote(uint8_t note, uint8_t channel, uint8_t velocity); // NEW: Note-based control
    void printNoteToRelayConfiguration(); // NEW: Print note mappings

    // Keep existing relay control methods
    void controlFromMIDI(uint8_t track, uint8_t velocity); // DEPRECATED but keep for compatibility
    bool isSystemReadyForRetrigger() const;
};
```

#### 2.2 Implementation Changes (`relay_controller.cpp`)

**Update initialization:**

```cpp
void RelayController::loadNoteToRelayConfiguration()
{
    NoteToRelayMapping mappings[] = NOTE_TO_RELAY_MAPPINGS;
    for (uint8_t i = 0; i < NUM_NOTE_MAPPINGS; i++)
    {
        noteToRelayMappings[i] = mappings[i];
    }
}

void RelayController::initialize()
{
    loadNoteToRelayConfiguration();

    // Initialize relay input pins (for start/stop triggers)
    for (uint8_t i = 0; i < NUM_RELAY_MAPPINGS; i++)
    {
        pinMode(relayPins[i], INPUT_PULLUP);
        relayInputStates[i] = digitalRead(relayPins[i]);
    }

    // ... rest of existing initialization
    printNoteToRelayConfiguration();
}
```

**Add new note-based control method:**

```cpp
void RelayController::controlFromMIDINote(uint8_t note, uint8_t channel, uint8_t velocity)
{
    // Find matching note in our mapping
    for (uint8_t i = 0; i < NUM_NOTE_MAPPINGS; i++)
    {
        if (noteToRelayMappings[i].note == note &&
            (noteToRelayMappings[i].channel == channel || noteToRelayMappings[i].channel == 255))
        {
            if (velocity > 0) // Note ON
            {
                // Find relay index from pin
                for (uint8_t j = 0; j < NUM_RELAYS; j++)
                {
                    if (relayPins[j] == noteToRelayMappings[i].relayPin)
                    {
                        triggerPulse(j);
                        DBG_SERIAL.print("MIDI Note ");
                        DBG_SERIAL.print(note);
                        DBG_SERIAL.print(" triggered relay ");
                        DBG_SERIAL.println(j + 1);
                        break;
                    }
                }
            }
            break;
        }
    }
}
```

**Update trigger detection:**

```cpp
bool RelayController::checkForStartTrigger()
{
    uint32_t currentTime = millis();

    for (uint8_t i = 0; i < NUM_RELAY_MAPPINGS; i++)
    {
        uint8_t currentState = digitalRead(relayPins[i]);

        // Check for state change with debouncing
        if (currentState != relayInputStates[i] &&
            (currentTime - lastDebounceTime[i]) > RELAY_DEBOUNCE_MS)
        {
            relayInputStates[i] = currentState;
            lastDebounceTime[i] = currentTime;

            // Trigger on LOW (assuming active LOW inputs)
            if (currentState == LOW)
            {
                DBG_SERIAL.print("Relay input ");
                DBG_SERIAL.print(i + 1);
                DBG_SERIAL.println(" triggered playback start");
                return true;
            }
        }
    }

    return false;
}
```

### Step 3: Update MIDI Player (`midi_player.h` and `midi_player.cpp`)

#### 3.1 Header File Changes (`midi_player.h`)

**Simplify file management:**

```cpp
class MIDIPlayer
{
private:
    MD_MIDIFile SMF;
    PlaybackState state;
    uint32_t waitStartTime;
    uint32_t lastEventTime;

    // Remove multi-file support
    static const char* masterMidiFile;
    static RelayController *relayController;

    void midiSilence();
    bool loadMasterSong();  // Replace loadNextSong/loadSpecificSong

public:
    MIDIPlayer();
    void initialize();
    void initializeMIDI();

    // Simplified playback - no file selection needed
    void handlePlayback(bool isTriggered, bool isSystemReady);

    bool isPlaying() const;
    void listMIDITracks();

    // Static setup methods
    static void setRelayController(RelayController *controller);
    static void setMasterMidiFile(const char* filename);

    // Remove file list methods
    // static void initializeMidiFileList(); // REMOVE
};
```

#### 3.2 Implementation Changes (`midi_player.cpp`)

**Simplify initialization:**

```cpp
// Static member definitions
MIDIPlayer *MIDIPlayer::instance = nullptr;
RelayController *MIDIPlayer::relayController = nullptr;
const char* MIDIPlayer::masterMidiFile = MASTER_MIDI_FILE;

void MIDIPlayer::initialize()
{
    SMF.setMidiHandler(midiCallback);
    SMF.setSysexHandler(sysexCallback);
    SDCardManager::setupMIDIFile(SMF);
    setInstance(this);

    DBG_SERIAL.print("MIDI Player initialized with master file: ");
    DBG_SERIAL.println(masterMidiFile);
}
```

**Update playback handling:**

```cpp
void MIDIPlayer::handlePlayback(bool isTriggered, bool isSystemReady)
{
    switch (state)
    {
    case STATE_IDLE:
        if (isTriggered && isSystemReady)
        {
            state = STATE_TRIGGERED;
            DEBUGS("\nPlayback triggered - loading master song");
        }
        break;

    case STATE_TRIGGERED:
        if (loadMasterSong())
        {
            state = STATE_PLAYING;
            lastEventTime = millis();
            DBG_SERIAL.println("\nPLAYING MASTER SONG");
        }
        else
        {
            waitStartTime = millis();
            state = STATE_COOLDOWN;
            DBG_SERIAL.println("\nCOOLDOWN (load failed)");
        }
        break;

    case STATE_PLAYING:
        // Same event processing logic
        if (!SMF.isEOF())
        {
            uint32_t currentTime = millis();
            if ((currentTime - lastEventTime) >= 1)
            {
                if (SMF.getNextEvent())
                {
                    lastEventTime = currentTime;
                }
            }
        }
        else
        {
            state = STATE_END;
        }
        break;

    // ... rest remains the same
    }
}
```

**Update MIDI callback for note-based control:**

```cpp
void MIDIPlayer::midiCallback(midi_event *pev)
{
    if (!pev || !instance) return;

#if USE_MIDI
    // Send MIDI data via Serial1 (hardware MIDI out)
    if ((pev->data[0] >= 0x80) && (pev->data[0] <= 0xEF))
    {
        Serial1.write(pev->data[0] | pev->channel);
        if (pev->size > 1) Serial1.write(pev->data[1]);
        if (pev->size > 2) Serial1.write(pev->data[2]);
    }
#endif

    // NEW: Control relays based on specific MIDI notes
    if (relayController && (pev->data[0] & 0xF0) == 0x90 && pev->size >= 3)
    {
        uint8_t note = pev->data[1];
        uint8_t velocity = pev->data[2];

        // Use note-based control instead of track-based
        relayController->controlFromMIDINote(note, pev->channel, velocity);
    }

#if !USE_MIDI
    // Debug output
    DEBUG("\nCh");
    DEBUG(pev->channel + 1);
    DEBUG(" Note:");
    DEBUG(pev->data[1]);
    DEBUG(" Vel:");
    DEBUG(pev->data[2]);
#endif
}
```

### Step 4: Update Main Application (`main.cpp`)

**Simplify setup and loop:**

```cpp
void setup()
{
    initializeHardware();

    // Initialize all modules
    midiPlayer.initializeMIDI();
    SDCardManager::initialize();
    proximitySensor.initialize();
    relayController.initialize();

    // Set relay controller reference for MIDI callbacks
    MIDIPlayer::setRelayController(&relayController);

    // Set master MIDI file
    MIDIPlayer::setMasterMidiFile(MASTER_MIDI_FILE);

    // Print configuration for verification
    relayController.printNoteToRelayConfiguration();

    // Setup MIDI file handling
    midiPlayer.initialize();

    DBG_SERIAL.println("MIDI Player with Note-Triggered Relays ready!");
}

void loop()
{
    // Update all systems
    proximitySensor.update();
    relayController.update();

    // Check for triggers
    bool proximityTriggered = proximitySensor.getTriggeredState();
    bool relayTriggered = relayController.checkForStartTrigger();
    bool isTriggered = proximityTriggered || relayTriggered;

    // Check system readiness
    bool isSystemReady = relayController.isSystemReadyForRetrigger();

    // Reset proximity trigger if cooldown has passed
    if (proximitySensor.shouldResetTrigger() && isSystemReady)
    {
        proximitySensor.resetTrigger();
    }

    // Handle playback (simplified - no file selection)
    midiPlayer.handlePlayback(isTriggered, isSystemReady);
}
```

### Step 5: MIDI File Preparation

#### 5.1 Prepare Your Master MIDI File

1. **Choose your base MIDI file** (e.g., `knocking4.mid`)
2. **Edit the MIDI file** to include the specific notes that should trigger relays:
   - **C4 (MIDI note 60)** → triggers RELAY_PIN_1
   - **A3 (MIDI note 57)** → triggers RELAY_PIN_2
   - **G1 (MIDI note 31)** → triggers RELAY_PIN_3

#### 5.2 MIDI File Structure Recommendations

- Use **separate MIDI channels** for different relay groups if needed
- Place trigger notes on **dedicated tracks** for easier editing
- Consider using **short note durations** to prevent multiple triggers
- Test with **different velocities** to ensure consistent triggering

### Step 6: Testing and Validation

#### 6.1 Create Test Sequence

```cpp
// Add to config.h for testing
#define ENABLE_TEST_MODE true

// Add test notes in sequence
#define TEST_SEQUENCE_NOTES {60, 57, 31} // C4, A3, G1
```

#### 6.2 Validation Checklist

- [ ] Single MIDI file loads correctly
- [ ] Note mappings trigger correct relays
- [ ] Relay pulse sequences work properly
- [ ] System timing remains stable
- [ ] Debug output shows correct note→relay mapping
- [ ] Physical relay inputs still trigger playback start/stop
- [ ] Proximity sensor integration works

### Step 7: Migration Strategy

#### 7.1 Gradual Migration Approach

1. **Phase 1**: Implement configuration changes while keeping both systems
2. **Phase 2**: Add note-based control alongside existing track-based control
3. **Phase 3**: Test thoroughly with both systems active
4. **Phase 4**: Remove old file-selection code
5. **Phase 5**: Clean up and optimize

#### 7.2 Backward Compatibility (Optional)

Keep a compile-time flag to switch between modes:

```cpp
// In config.h
#define USE_NOTE_BASED_CONTROL true  // true = new system, false = old system
```

## Benefits of This Refactoring

1. **Simplified File Management**: Single MIDI file instead of multiple files
2. **More Flexible Control**: Any note can trigger any relay
3. **Easier MIDI Composition**: Standard MIDI editing tools can be used
4. **Better Timing**: More precise control over when relays trigger
5. **Reduced Memory Usage**: Only one MIDI file loaded at a time
6. **Easier Testing**: Single file to modify for different sequences

## Potential Challenges

1. **MIDI File Editing**: Need to create/edit MIDI files with specific trigger notes
2. **Note Conflicts**: Ensure trigger notes don't conflict with musical content
3. **Timing Precision**: May need to adjust timing for relay responsiveness
4. **Debug Complexity**: More complex note-based debugging vs. simple file selection

## Next Steps

1. Back up your current working codebase
2. Start with configuration changes (`config.h`)
3. Implement relay controller changes
4. Test relay triggering with simple MIDI input
5. Update MIDI player for single-file operation
6. Prepare and test your master MIDI file
7. Full system integration testing

This refactoring will give you much more flexibility in controlling your relay-triggered solenoids while simplifying the overall system architecture.
