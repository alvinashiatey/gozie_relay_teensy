#ifndef SOLENOID_CONTROLLER_H
#define SOLENOID_CONTROLLER_H

#include <Arduino.h>
#include "config.h"

// Pulse sequence states for HIGH-LOW-HIGH pattern
enum PulseState
{
        PULSE_IDLE,
        PULSE_FIRST_HIGH,
        PULSE_LOW,
        PULSE_SECOND_HIGH
};

class SolenoidController
{
private:
        PulseState solenoidStates[NUM_SOLENOIDS];
        uint32_t solenoidTimers[NUM_SOLENOIDS];
        mutable uint32_t lastSolenoidActivation;
        const uint8_t solenoidPins[NUM_SOLENOIDS] = {RELAY_PIN_1, RELAY_PIN_2, RELAY_PIN_3};

        // Timing for HIGH-LOW-HIGH pulse sequence (in milliseconds)
        static const uint32_t PULSE_HIGH_DURATION = 25;       // First HIGH duration
        static const uint32_t PULSE_LOW_DURATION = 15;        // LOW duration
        static const uint32_t PULSE_FINAL_HIGH_DURATION = 25; // Second HIGH duration

        void ensureRestState(uint8_t solenoidIndex);

public:
        SolenoidController();
        void initialize();
        void update();
        void triggerPulse(uint8_t solenoidIndex);
        void controlFromMIDI(uint8_t track, uint8_t velocity);
        bool allInactive() const;
        bool isSystemReadyForRetrigger() const;
        void emergencyStop();          // Force all solenoids OFF immediately
        bool verifyRestStates() const; // Verify all solenoids are OFF when idle
        void forceAllOff();            // Force all solenoids OFF (less aggressive than emergency stop)
};

#endif // SOLENOID_CONTROLLER_H