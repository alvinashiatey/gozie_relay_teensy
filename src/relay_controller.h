#ifndef RELAY_CONTROLLER_H
#define RELAY_CONTROLLER_H

#include <Arduino.h>
#include "config.h"

// Pulse sequence states for solenoid control
enum PulseState
{
        PULSE_IDLE,
        PULSE_FIRST_HIGH,
        PULSE_LOW,
        PULSE_SECOND_HIGH
};

// Pulse timing constants (from solenoid_controller.h)
#define PULSE_HIGH_DURATION 25       // First HIGH duration (ms)
#define PULSE_LOW_DURATION 15        // LOW duration (ms)
#define PULSE_FINAL_HIGH_DURATION 25 // Second HIGH duration (ms)

// Solenoid Control Logic
// Set to true if solenoids are OFF when pin is HIGH, ON when pin is LOW (active low)
// Set to false if solenoids are OFF when pin is LOW, ON when pin is HIGH (active high)
#define SOLENOID_ACTIVE_LOW true

// Solenoid Output Pins (same as relay pins for direct control)
#define SOLENOID_PIN_1 2 // Output pin to control solenoid 1
#define SOLENOID_PIN_2 3 // Output pin to control solenoid 2
#define SOLENOID_PIN_3 4 // Output pin to control solenoid 3
#define NUM_SOLENOIDS 3

class RelayController
{
private:
        RelayMapping relayMappings[NUM_RELAY_MAPPINGS];
        uint8_t relayStates[NUM_RELAY_MAPPINGS];
        uint32_t lastDebounceTime[NUM_RELAY_MAPPINGS];

        // Solenoid control state
        PulseState solenoidStates[NUM_SOLENOIDS];
        uint32_t solenoidTimers[NUM_SOLENOIDS];
        uint32_t lastSolenoidActivation;
        const uint8_t solenoidPins[NUM_SOLENOIDS] = {SOLENOID_PIN_1, SOLENOID_PIN_2, SOLENOID_PIN_3};

        void loadRelayConfiguration();

        // Solenoid control helper functions
        void setSolenoidON(uint8_t pin);
        void setSolenoidOFF(uint8_t pin);
        bool isSolenoidOFF(uint8_t pin) const;
        void triggerPulse(uint8_t solenoidIndex);
        void updateSolenoids();
        bool allSolenoidsInactive() const;
        void emergencyStop();
        bool verifyRestStates() const;
        void forceAllOff();

public:
        RelayController();
        void initialize();
        void update();
        uint8_t checkForTriggeredRelay(); // Returns MIDI file index, or 255 if none triggered
        void printConfiguration();

        // Solenoid control from MIDI
        void controlFromMIDI(uint8_t track, uint8_t velocity);
        bool isSystemReadyForRetrigger() const;
};

#endif // RELAY_CONTROLLER_H
