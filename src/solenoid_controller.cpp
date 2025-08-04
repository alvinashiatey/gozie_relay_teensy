#include "solenoid_controller.h"

// Debug macros
#if USE_MIDI
#define DEBUG(x)
#define DEBUGX(x)
#define DEBUGS(s)
#else
#define DEBUG(x) Serial.print(x)
#define DEBUGX(x) Serial.print(x, HEX)
#define DEBUGS(s) Serial.print(F(s))
#endif

#define DBG_SERIAL Serial

SolenoidController::SolenoidController() : lastSolenoidActivation(0)
{
        for (uint8_t i = 0; i < NUM_SOLENOIDS; i++)
        {
                solenoidStates[i] = PULSE_IDLE;
                solenoidTimers[i] = 0;
        }
}

void SolenoidController::initialize()
{
        // Initialize solenoid relay pins
        for (uint8_t i = 0; i < NUM_SOLENOIDS; i++)
        {
                pinMode(solenoidPins[i], OUTPUT);
                digitalWrite(solenoidPins[i], LOW);
                solenoidStates[i] = PULSE_IDLE;
                solenoidTimers[i] = 0;
        }

        DBG_SERIAL.println("Solenoids initialized with HIGH-LOW-HIGH pulse mode");
}

void SolenoidController::update()
{
        uint32_t currentTime = millis();

        // Update pulse sequence for each solenoid
        for (uint8_t i = 0; i < NUM_SOLENOIDS; i++)
        {
                uint32_t elapsedTime = currentTime - solenoidTimers[i];

                switch (solenoidStates[i])
                {
                case PULSE_FIRST_HIGH:
                        if (elapsedTime >= PULSE_HIGH_DURATION)
                        {
                                // Transition to LOW phase
                                digitalWrite(solenoidPins[i], LOW);
                                solenoidStates[i] = PULSE_LOW;
                                solenoidTimers[i] = currentTime;

                                DEBUG("\nSolenoid ");
                                DEBUG(i + 1);
                                DEBUG(" -> LOW");
                        }
                        break;

                case PULSE_LOW:
                        if (elapsedTime >= PULSE_LOW_DURATION)
                        {
                                // Transition to second HIGH phase
                                digitalWrite(solenoidPins[i], HIGH);
                                solenoidStates[i] = PULSE_SECOND_HIGH;
                                solenoidTimers[i] = currentTime;

                                DEBUG("\nSolenoid ");
                                DEBUG(i + 1);
                                DEBUG(" -> HIGH (2nd)");
                        }
                        break;

                case PULSE_SECOND_HIGH:
                        if (elapsedTime >= PULSE_FINAL_HIGH_DURATION)
                        {
                                // Complete the pulse sequence
                                digitalWrite(solenoidPins[i], LOW);
                                solenoidStates[i] = PULSE_IDLE;

                                DEBUG("\nSolenoid ");
                                DEBUG(i + 1);
                                DEBUG(" pulse complete");
                        }
                        break;

                case PULSE_IDLE:
                default:
                        // Nothing to do when idle
                        break;
                }
        }
}

void SolenoidController::triggerPulse(uint8_t solenoidIndex)
{
        if (solenoidIndex >= NUM_SOLENOIDS)
                return;

        // Only start a new pulse if the solenoid is idle
        if (solenoidStates[solenoidIndex] == PULSE_IDLE)
        {
                // Start the HIGH-LOW-HIGH pulse sequence
                digitalWrite(solenoidPins[solenoidIndex], HIGH);
                solenoidStates[solenoidIndex] = PULSE_FIRST_HIGH;
                solenoidTimers[solenoidIndex] = millis();
                lastSolenoidActivation = millis(); // Track when any solenoid was last activated

                DEBUG("\nSolenoid ");
                DEBUG(solenoidIndex + 1);
                DEBUG(" pulse started (HIGH)");
        }
        else
        {
                DEBUG("\nSolenoid ");
                DEBUG(solenoidIndex + 1);
                DEBUG(" busy - pulse ignored");
        }
}

void SolenoidController::controlFromMIDI(uint8_t track, uint8_t velocity)
{
        // Map MIDI tracks to solenoids
        // Track 0 -> Solenoid 1
        // Track 1 -> Solenoid 2
        // Track 2 -> Solenoid 3
        // Additional tracks can be ignored or mapped as needed

        if (track < NUM_SOLENOIDS && velocity > 0)
        {
                triggerPulse(track);
        }
}

bool SolenoidController::allInactive() const
{
        for (uint8_t i = 0; i < NUM_SOLENOIDS; i++)
        {
                if (solenoidStates[i] != PULSE_IDLE)
                {
                        return false;
                }
        }
        return true;
}

bool SolenoidController::isSystemReadyForRetrigger() const
{
        uint32_t currentTime = millis();

        // Check if all solenoids are inactive
        if (!allInactive())
        {
                DBG_SERIAL.println("\nSystem not ready: solenoids active");
                return false;
        }

        // Check if enough time has passed since last solenoid activation
        // This ensures all solenoid pulses have completed plus some buffer time
        // Total pulse time = PULSE_HIGH_DURATION + PULSE_LOW_DURATION + PULSE_FINAL_HIGH_DURATION
        uint32_t totalPulseTime = PULSE_HIGH_DURATION + PULSE_LOW_DURATION + PULSE_FINAL_HIGH_DURATION;
        if (lastSolenoidActivation != 0 &&
            (currentTime - lastSolenoidActivation) < (totalPulseTime + 500))
        {
                DBG_SERIAL.println("\nSystem not ready: waiting for pulse cooldown");
                return false;
        }

        return true;
}
