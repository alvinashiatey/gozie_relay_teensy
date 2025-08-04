# MIDI Player Codebase Refactoring Guide

This guide outlines the steps to refactor the existing MIDI player codebase to make it more configurable and maintainable.

## Current Issues to Address

1. MIDI files are hardcoded in `midi_player.cpp`
2. Relay pin to MIDI file mapping is hardcoded
3. Solenoid rest state management needs improvement
4. Configuration is scattered across multiple files

## Refactoring Goals

1. **Configurable MIDI Files**: Define all MIDI files in `config.h`
2. **Configurable Pin Mapping**: Map relay pins to specific MIDI files from config
3. **Proper Solenoid Rest State**: Ensure solenoids are always OFF when not active
4. **Centralized Configuration**: Move all configuration to `config.h`

---

## Step 1: Update `config.h` with MIDI File Configuration

### Current State

```cpp
// Hardcoded in midi_player.cpp:
const char *const MIDIPlayer::TUNE_LIST[] = {
    "knocking.mid",
    "knocking2.mid",
    "knocking3.mid",
};
```

### Refactored State

Add to `config.h`:

```cpp
// MIDI File Configuration
#define MAX_MIDI_FILES 8
#define MIDI_FILE_1 "knocking.mid"
#define MIDI_FILE_2 "knocking2.mid"
#define MIDI_FILE_3 "knocking3.mid"
#define MIDI_FILE_4 "silence.mid"      // Add more as needed
#define MIDI_FILE_5 "song5.mid"
#define MIDI_FILE_6 "song6.mid"
#define MIDI_FILE_7 "song7.mid"
#define MIDI_FILE_8 "song8.mid"

// Relay Pin to MIDI File Mapping
typedef struct {
    uint8_t pin;
    uint8_t midiFileIndex;  // 0-based index into MIDI file array
    const char* description;
} RelayMapping;

#define NUM_RELAY_MAPPINGS 3
#define RELAY_MAPPINGS { \
    {RELAY_PIN_1, 0, "Relay 1 -> knocking.mid"}, \
    {RELAY_PIN_2, 1, "Relay 2 -> knocking2.mid"}, \
    {RELAY_PIN_3, 2, "Relay 3 -> knocking3.mid"} \
}

// MIDI File List (to be used in midi_player.cpp)
#define MIDI_FILE_LIST { \
    MIDI_FILE_1, MIDI_FILE_2, MIDI_FILE_3, MIDI_FILE_4, \
    MIDI_FILE_5, MIDI_FILE_6, MIDI_FILE_7, MIDI_FILE_8 \
}
```

---

## Step 2: Refactor `midi_player.h` and `midi_player.cpp`

### Changes to `midi_player.h`

```cpp
class MIDIPlayer {
private:
    // Remove hardcoded TUNE_LIST
    static const char* midiFiles[MAX_MIDI_FILES];
    static uint8_t activeMidiFileCount;

    // Add configuration loading
    void loadConfiguration();

public:
    // Update method signatures
    bool loadSpecificSong(uint8_t fileIndex);
    static void initializeMidiFileList();
};
```

### Changes to `midi_player.cpp`

#### Remove hardcoded arrays:

```cpp
// REMOVE THESE:
// const char *const MIDIPlayer::TUNE_LIST[] = { ... };
// const uint8_t MIDIPlayer::TUNE_COUNT = ...;
```

#### Add configurable file list:

```cpp
// Add these static members
const char* MIDIPlayer::midiFiles[MAX_MIDI_FILES] = MIDI_FILE_LIST;
uint8_t MIDIPlayer::activeMidiFileCount = 0;

void MIDIPlayer::initializeMidiFileList() {
    // Count non-empty file entries
    activeMidiFileCount = 0;
    for (uint8_t i = 0; i < MAX_MIDI_FILES; i++) {
        if (strlen(midiFiles[i]) > 0) {
            activeMidiFileCount++;
        } else {
            break; // Stop at first empty entry
        }
    }

    DBG_SERIAL.print("Loaded ");
    DBG_SERIAL.print(activeMidiFileCount);
    DBG_SERIAL.println(" MIDI files from configuration");
}
```

#### Update file loading methods:

```cpp
bool MIDIPlayer::loadSpecificSong(uint8_t fileIndex) {
    if (fileIndex >= activeMidiFileCount) {
        DBG_SERIAL.print("Invalid file index: ");
        DBG_SERIAL.print(fileIndex);
        DBG_SERIAL.print(" (max: ");
        DBG_SERIAL.print(activeMidiFileCount - 1);
        DBG_SERIAL.println(")");
        return false;
    }

    currentTune = fileIndex;

    DBG_SERIAL.print("\nLoading specific file: ");
    DBG_SERIAL.print(midiFiles[currentTune]);
    DBG_SERIAL.print(" (index ");
    DBG_SERIAL.print(fileIndex);
    DBG_SERIAL.println(")");

    int result = SMF.load(midiFiles[currentTune]);
    if (result != MD_MIDIFile::E_OK) {
        DBG_SERIAL.print(" - Load error: ");
        DBG_SERIAL.print(result);
        return false;
    }

    DBG_SERIAL.println(" - Success");
    return true;
}
```

---

## Step 3: Refactor `relay_controller.h` and `relay_controller.cpp`

### Changes to `relay_controller.h`

```cpp
#include "config.h"

class RelayController {
private:
    RelayMapping relayMappings[NUM_RELAY_MAPPINGS];
    uint8_t relayStates[NUM_RELAY_MAPPINGS];
    uint32_t lastDebounceTime[NUM_RELAY_MAPPINGS];

    void loadRelayConfiguration();

public:
    void initialize();
    void update();
    uint8_t checkForTriggeredRelay(); // Returns MIDI file index, not relay index
    void printConfiguration();
};
```

### Changes to `relay_controller.cpp`

```cpp
void RelayController::loadRelayConfiguration() {
    RelayMapping mappings[] = RELAY_MAPPINGS;
    for (uint8_t i = 0; i < NUM_RELAY_MAPPINGS; i++) {
        relayMappings[i] = mappings[i];
        relayStates[i] = HIGH; // Assuming active LOW relays
        lastDebounceTime[i] = 0;
    }
}

void RelayController::initialize() {
    loadRelayConfiguration();

    for (uint8_t i = 0; i < NUM_RELAY_MAPPINGS; i++) {
        pinMode(relayMappings[i].pin, INPUT_PULLUP);
        relayStates[i] = digitalRead(relayMappings[i].pin);

        DBG_SERIAL.print("Relay ");
        DBG_SERIAL.print(i + 1);
        DBG_SERIAL.print(" on pin ");
        DBG_SERIAL.print(relayMappings[i].pin);
        DBG_SERIAL.print(" -> MIDI file index ");
        DBG_SERIAL.print(relayMappings[i].midiFileIndex);
        DBG_SERIAL.print(" (");
        DBG_SERIAL.print(relayMappings[i].description);
        DBG_SERIAL.println(")");
    }
}

uint8_t RelayController::checkForTriggeredRelay() {
    uint32_t currentTime = millis();

    for (uint8_t i = 0; i < NUM_RELAY_MAPPINGS; i++) {
        uint8_t currentState = digitalRead(relayMappings[i].pin);

        // Check for state change with debouncing
        if (currentState != relayStates[i] &&
            (currentTime - lastDebounceTime[i]) > RELAY_DEBOUNCE_MS) {

            relayStates[i] = currentState;
            lastDebounceTime[i] = currentTime;

            // Trigger on LOW (assuming active LOW relays)
            if (currentState == LOW) {
                DBG_SERIAL.print("Relay ");
                DBG_SERIAL.print(i + 1);
                DBG_SERIAL.print(" triggered -> MIDI file index ");
                DBG_SERIAL.println(relayMappings[i].midiFileIndex);

                return relayMappings[i].midiFileIndex;
            }
        }
    }

    return 255; // No trigger
}
```

---

## Step 4: Fix Solenoid Rest State (OFF when inactive)

### Issue

Currently, solenoids might not be properly returning to OFF state.

### Changes to `solenoid_controller.h`

```cpp
// Add explicit rest state management
class SolenoidController {
private:
    void ensureRestState(uint8_t solenoidIndex);
    void forceAllOff();

public:
    void emergencyStop(); // Force all solenoids OFF immediately
    bool verifyRestStates(); // Verify all solenoids are OFF when idle
};
```

### Changes to `solenoid_controller.cpp`

#### Add rest state verification:

```cpp
void SolenoidController::initialize() {
    // Initialize solenoid relay pins
    for (uint8_t i = 0; i < NUM_SOLENOIDS; i++) {
        pinMode(solenoidPins[i], OUTPUT);
        digitalWrite(solenoidPins[i], LOW); // Ensure OFF state
        solenoidStates[i] = PULSE_IDLE;
        solenoidTimers[i] = 0;
    }

    DBG_SERIAL.println("Solenoids initialized - all set to OFF (rest state)");

    // Verify all are actually OFF
    if (verifyRestStates()) {
        DBG_SERIAL.println("Rest state verification: PASSED");
    } else {
        DBG_SERIAL.println("Rest state verification: FAILED");
    }
}

void SolenoidController::ensureRestState(uint8_t solenoidIndex) {
    if (solenoidIndex >= NUM_SOLENOIDS) return;

    if (solenoidStates[solenoidIndex] == PULSE_IDLE) {
        digitalWrite(solenoidPins[solenoidIndex], LOW);
    }
}

void SolenoidController::emergencyStop() {
    for (uint8_t i = 0; i < NUM_SOLENOIDS; i++) {
        digitalWrite(solenoidPins[i], LOW);
        solenoidStates[i] = PULSE_IDLE;
    }
    DBG_SERIAL.println("EMERGENCY STOP - All solenoids forced OFF");
}

bool SolenoidController::verifyRestStates() {
    for (uint8_t i = 0; i < NUM_SOLENOIDS; i++) {
        if (digitalRead(solenoidPins[i]) != LOW) {
            DBG_SERIAL.print("WARNING: Solenoid ");
            DBG_SERIAL.print(i + 1);
            DBG_SERIAL.println(" is not in rest state (OFF)");
            return false;
        }
    }
    return true;
}
```

#### Update the pulse completion:

```cpp
case PULSE_SECOND_HIGH:
    if (elapsedTime >= PULSE_FINAL_HIGH_DURATION) {
        // Complete the pulse sequence - ENSURE OFF STATE
        digitalWrite(solenoidPins[i], LOW);
        solenoidStates[i] = PULSE_IDLE;

        // Double-check the pin is actually LOW
        delayMicroseconds(100); // Brief delay for pin to settle
        if (digitalRead(solenoidPins[i]) != LOW) {
            DBG_SERIAL.print("WARNING: Solenoid ");
            DBG_SERIAL.print(i + 1);
            DBG_SERIAL.println(" failed to return to OFF state");
            digitalWrite(solenoidPins[i], LOW); // Force it again
        }

        DEBUG("\nSolenoid ");
        DEBUG(i + 1);
        DEBUG(" pulse complete - verified OFF");
    }
    break;
```

---

## Step 5: Update `main.cpp` Initialization

```cpp
void setup() {
    initializeHardware();

    // Initialize MIDI file configuration first
    MIDIPlayer::initializeMidiFileList();

    // Initialize all modules
    midiPlayer.initializeMIDI();
    SDCardManager::initialize();
    relayController.initialize();
    solenoidController.initialize();

    // Print configuration for verification
    relayController.printConfiguration();

    // Setup MIDI file handling
    midiPlayer.initialize();

    // Final safety check
    if (!solenoidController.verifyRestStates()) {
        DBG_SERIAL.println("ERROR: Solenoids not in proper rest state");
        solenoidController.emergencyStop();
    }

    DBG_SERIAL.println("MIDI Player with Configurable Relay Control ready!");
}
```

---

## Step 6: Implementation Checklist

### Phase 1: Configuration Setup

- [ ] Update `config.h` with MIDI file definitions
- [ ] Add relay mapping structure to `config.h`
- [ ] Test configuration compilation

### Phase 2: MIDI Player Refactoring

- [ ] Remove hardcoded TUNE_LIST from `midi_player.cpp`
- [ ] Implement configurable file loading
- [ ] Add `initializeMidiFileList()` method
- [ ] Test MIDI file loading with new system

### Phase 3: Relay Controller Refactoring

- [ ] Implement configurable relay mappings
- [ ] Update `checkForTriggeredRelay()` to return MIDI file index
- [ ] Add configuration printing for debugging
- [ ] Test relay triggering with new mapping

### Phase 4: Solenoid Rest State Fix

- [ ] Add rest state verification methods
- [ ] Implement emergency stop functionality
- [ ] Update pulse completion with verification
- [ ] Test solenoid behavior under all conditions

### Phase 5: Integration Testing

- [ ] Test complete system with new configuration
- [ ] Verify relay-to-MIDI file mapping works correctly
- [ ] Confirm solenoids return to OFF state properly
- [ ] Performance testing under continuous operation

---

## Benefits After Refactoring

1. **Easy Configuration**: Change MIDI files and pin mappings without code changes
2. **Scalability**: Easy to add more relays and MIDI files
3. **Reliability**: Proper solenoid rest state management prevents hardware issues
4. **Maintainability**: Centralized configuration makes debugging easier
5. **Flexibility**: Can easily swap MIDI files or change pin assignments

---

## Future Enhancements

1. **Runtime Configuration**: Load configuration from SD card JSON file
2. **Web Interface**: Configure mappings via web interface
3. **MIDI Effects**: Add volume, tempo, and effect controls
4. **Diagnostics**: Enhanced monitoring and logging
5. **Multiple Patterns**: Support for complex trigger patterns
