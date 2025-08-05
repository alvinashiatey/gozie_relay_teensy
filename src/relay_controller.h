#ifndef RELAY_CONTROLLER_H
#define RELAY_CONTROLLER_H

#include <Arduino.h>
#include "config.h"

// Pulse sequence states for relay control
enum PulseState
{
        PULSE_IDLE,
        PULSE_FIRST_HIGH,
        PULSE_LOW,
        PULSE_SECOND_HIGH
};

// Pulse timing constants (from relay_controller.h)
#define PULSE_HIGH_DURATION 25       // First HIGH duration (ms)
#define PULSE_LOW_DURATION 15        // LOW duration (ms)
#define PULSE_FINAL_HIGH_DURATION 25 // Second HIGH duration (ms)

// Relay Control Logic
// Set to true if relays are OFF when pin is HIGH, ON when pin is LOW (active low)
// Set to false if relays are OFF when pin is LOW, ON when pin is HIGH (active high)
#define RELAY_ACTIVE_LOW true

// Relay Output Pins (same as relay pins for direct control)
#define NUM_RELAYS 6

class RelayController
{
private:
        // Replace relay-to-file mappings with note-to-relay mappings
        NoteToRelayMapping noteToRelayMappings[NUM_NOTE_MAPPINGS];

        // Keep existing relay input state tracking for start/stop triggers
        uint8_t relayInputStates[NUM_RELAY_MAPPINGS];
        uint32_t lastDebounceTime[NUM_RELAY_MAPPINGS];

        // Keep existing pulse control
        PulseState relayPinStates[NUM_RELAYS];
        uint32_t relayTimers[NUM_RELAYS];
        uint32_t lastRelayActivation;
        const uint8_t relayPins[NUM_RELAYS] = {RELAY_PIN_1, RELAY_PIN_2, RELAY_PIN_3, RELAY_PIN_4, RELAY_PIN_5, RELAY_PIN_6};

        void loadNoteToRelayConfiguration();

        // Relay control helper functions
        void setRelayON(uint8_t pin);
        void setRelayOFF(uint8_t pin);
        bool isRelayOFF(uint8_t pin) const;
        void triggerPulse(uint8_t relayIndex);
        void updateRelays();
        bool allRelaysInactive() const;
        void emergencyStop();
        bool verifyRestStates() const;
        void forceAllOff();

public:
        RelayController();
        void initialize();
        void update();

        // Updated methods
        bool checkForStartTrigger();                                               // Returns true if any relay triggered (replaces file selection)
        void controlFromMIDINote(uint8_t note, uint8_t channel, uint8_t velocity); // NEW: Note-based control
        void printNoteToRelayConfiguration();                                      // NEW: Print note mappings

        // Legacy methods (for backward compatibility during migration)
        uint8_t checkForTriggeredRelay();                      // DEPRECATED: Returns MIDI file index, or 255 if none triggered
        void printConfiguration();                             // DEPRECATED: Use printNoteToRelayConfiguration instead
        void controlFromMIDI(uint8_t track, uint8_t velocity); // DEPRECATED but keep for compatibility

        bool isSystemReadyForRetrigger() const;
};

#endif // RELAY_CONTROLLER_H
