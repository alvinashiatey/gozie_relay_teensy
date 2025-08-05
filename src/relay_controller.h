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
#define NUM_RELAYS 3

class RelayController
{
private:
        RelayMapping relayMappings[NUM_RELAY_MAPPINGS];
        uint8_t relayStates[NUM_RELAY_MAPPINGS];
        uint32_t lastDebounceTime[NUM_RELAY_MAPPINGS];

        // Relay control state
        PulseState relayPinStates[NUM_RELAYS];
        uint32_t relayTimers[NUM_RELAYS];
        uint32_t lastRelayActivation;
        const uint8_t relayPins[NUM_RELAYS] = {RELAY_PIN_1, RELAY_PIN_2, RELAY_PIN_3};

        void loadRelayConfiguration();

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
        uint8_t checkForTriggeredRelay(); // Returns MIDI file index, or 255 if none triggered
        void printConfiguration();

        // Relay control from MIDI
        void controlFromMIDI(uint8_t track, uint8_t velocity);
        bool isSystemReadyForRetrigger() const;
};

#endif // RELAY_CONTROLLER_H
