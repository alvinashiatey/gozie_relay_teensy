#include "relay_controller.h"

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

// Helper functions for solenoid control logic
void RelayController::setSolenoidON(uint8_t pin)
{
        if (SOLENOID_ACTIVE_LOW)
        {
                digitalWrite(pin, LOW); // Active low: LOW = ON
        }
        else
        {
                digitalWrite(pin, HIGH); // Active high: HIGH = ON
        }
}

void RelayController::setSolenoidOFF(uint8_t pin)
{
        if (SOLENOID_ACTIVE_LOW)
        {
                digitalWrite(pin, HIGH); // Active low: HIGH = OFF
        }
        else
        {
                digitalWrite(pin, LOW); // Active high: LOW = OFF
        }
}

bool RelayController::isSolenoidOFF(uint8_t pin) const
{
        if (SOLENOID_ACTIVE_LOW)
        {
                return digitalRead(pin) == HIGH; // Active low: HIGH = OFF
        }
        else
        {
                return digitalRead(pin) == LOW; // Active high: LOW = OFF
        }
}

RelayController::RelayController() : lastSolenoidActivation(0)
{
        for (uint8_t i = 0; i < NUM_RELAY_MAPPINGS; i++)
        {
                relayStates[i] = HIGH; // Assuming active LOW relays
                lastDebounceTime[i] = 0;
        }

        // Initialize solenoid states
        for (uint8_t i = 0; i < NUM_SOLENOIDS; i++)
        {
                solenoidStates[i] = PULSE_IDLE;
                solenoidTimers[i] = 0;
        }
}

void RelayController::loadRelayConfiguration()
{
        RelayMapping mappings[] = RELAY_MAPPINGS;
        for (uint8_t i = 0; i < NUM_RELAY_MAPPINGS; i++)
        {
                relayMappings[i] = mappings[i];
                relayStates[i] = HIGH; // Assuming active LOW relays
                lastDebounceTime[i] = 0;
        }
}

void RelayController::initialize()
{
        loadRelayConfiguration();

        // Initialize relay pins as inputs
        for (uint8_t i = 0; i < NUM_RELAY_MAPPINGS; i++)
        {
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

        // Initialize solenoid pins as outputs
        for (uint8_t i = 0; i < NUM_SOLENOIDS; i++)
        {
                pinMode(solenoidPins[i], OUTPUT);
                setSolenoidOFF(solenoidPins[i]); // Ensure OFF state using proper logic
                solenoidStates[i] = PULSE_IDLE;
                solenoidTimers[i] = 0;
        }

        DBG_SERIAL.print("Solenoids initialized - all set to OFF (");
        DBG_SERIAL.print(SOLENOID_ACTIVE_LOW ? "ACTIVE_LOW" : "ACTIVE_HIGH");
        DBG_SERIAL.println(" logic)");

        // Show pin mapping for clarity
        DBG_SERIAL.println("Solenoid Output Pin Mapping:");
        for (uint8_t i = 0; i < NUM_SOLENOIDS; i++)
        {
                DBG_SERIAL.print("  Solenoid ");
                DBG_SERIAL.print(i + 1);
                DBG_SERIAL.print(" -> Output Pin ");
                DBG_SERIAL.println(solenoidPins[i]);
        }

        // Verify all are actually OFF
        if (verifyRestStates())
        {
                DBG_SERIAL.println("Rest state verification: PASSED");
        }
        else
        {
                DBG_SERIAL.println("Rest state verification: FAILED");
        }

        DBG_SERIAL.println("Relay controller with solenoid control initialized");
        printConfiguration();
}

void RelayController::update()
{
        // Update solenoid pulse sequences
        updateSolenoids();
}

void RelayController::updateSolenoids()
{
        uint32_t currentTime = millis();
        static uint32_t lastSafetyCheck = 0;

        // Periodic safety check every 1 second to ensure all idle solenoids are OFF
        if (currentTime - lastSafetyCheck > 1000)
        {
                for (uint8_t i = 0; i < NUM_SOLENOIDS; i++)
                {
                        if (solenoidStates[i] == PULSE_IDLE && !isSolenoidOFF(solenoidPins[i]))
                        {
                                setSolenoidOFF(solenoidPins[i]);
                                DBG_SERIAL.print("PERIODIC SAFETY: Forced solenoid ");
                                DBG_SERIAL.print(i + 1);
                                DBG_SERIAL.println(" OFF");
                        }
                }
                lastSafetyCheck = currentTime;
        }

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
                                setSolenoidOFF(solenoidPins[i]);
                                solenoidStates[i] = PULSE_LOW;
                                solenoidTimers[i] = currentTime;

                                DEBUG("\nSolenoid ");
                                DEBUG(i + 1);
                                DEBUG(" -> OFF (middle)");
                        }
                        break;

                case PULSE_LOW:
                        if (elapsedTime >= PULSE_LOW_DURATION)
                        {
                                // Transition to second HIGH phase
                                setSolenoidON(solenoidPins[i]);
                                solenoidStates[i] = PULSE_SECOND_HIGH;
                                solenoidTimers[i] = currentTime;

                                DEBUG("\nSolenoid ");
                                DEBUG(i + 1);
                                DEBUG(" -> ON (2nd)");
                        }
                        break;

                case PULSE_SECOND_HIGH:
                        if (elapsedTime >= PULSE_FINAL_HIGH_DURATION)
                        {
                                // Complete the pulse sequence - ENSURE OFF STATE
                                setSolenoidOFF(solenoidPins[i]);
                                solenoidStates[i] = PULSE_IDLE;

                                // Double-check the pin is actually OFF with multiple attempts
                                delayMicroseconds(100); // Brief delay for pin to settle
                                for (uint8_t attempts = 0; attempts < 3; attempts++)
                                {
                                        if (!isSolenoidOFF(solenoidPins[i]))
                                        {
                                                setSolenoidOFF(solenoidPins[i]);
                                                delayMicroseconds(50);
                                                DBG_SERIAL.print("WARNING: Solenoid ");
                                                DBG_SERIAL.print(i + 1);
                                                DBG_SERIAL.print(" required ");
                                                DBG_SERIAL.print(attempts + 1);
                                                DBG_SERIAL.println(" attempts to turn OFF");
                                        }
                                        else
                                        {
                                                break; // Successfully OFF
                                        }
                                }

                                DEBUG("\nSolenoid ");
                                DEBUG(i + 1);
                                DEBUG(" pulse complete - verified OFF");

                                // Final verification
                                if (!isSolenoidOFF(solenoidPins[i]))
                                {
                                        DBG_SERIAL.print("CRITICAL: Solenoid ");
                                        DBG_SERIAL.print(i + 1);
                                        DBG_SERIAL.println(" FAILED to turn OFF - potential overheating risk!");
                                }
                        }
                        break;

                case PULSE_IDLE:
                default:
                        // Ensure solenoid is OFF when idle - safety check
                        if (!isSolenoidOFF(solenoidPins[i]))
                        {
                                setSolenoidOFF(solenoidPins[i]);
                                DBG_SERIAL.print("SAFETY: Forced solenoid ");
                                DBG_SERIAL.print(i + 1);
                                DBG_SERIAL.println(" OFF (was unexpectedly ON while idle)");
                        }
                        break;
                }
        }
}

uint8_t RelayController::checkForTriggeredRelay()
{
        uint32_t currentTime = millis();

        for (uint8_t i = 0; i < NUM_RELAY_MAPPINGS; i++)
        {
                uint8_t currentState = digitalRead(relayMappings[i].pin);

                // Check for state change with debouncing
                if (currentState != relayStates[i] &&
                    (currentTime - lastDebounceTime[i]) > RELAY_DEBOUNCE_MS)
                {

                        relayStates[i] = currentState;
                        lastDebounceTime[i] = currentTime;

                        // Trigger on LOW (assuming active LOW relays)
                        if (currentState == LOW)
                        {
                                DBG_SERIAL.print("Relay ");
                                DBG_SERIAL.print(i + 1);
                                DBG_SERIAL.print(" triggered -> MIDI file index ");
                                DBG_SERIAL.println(relayMappings[i].midiFileIndex);

                                // Also trigger the corresponding solenoid
                                if (i < NUM_SOLENOIDS)
                                {
                                        triggerPulse(i);
                                        DBG_SERIAL.print("Triggered solenoid ");
                                        DBG_SERIAL.println(i + 1);
                                }

                                return relayMappings[i].midiFileIndex;
                        }
                }
        }

        return 255; // No trigger
}

void RelayController::printConfiguration()
{
        DBG_SERIAL.println("Relay to MIDI File Mapping:");
        for (uint8_t i = 0; i < NUM_RELAY_MAPPINGS; i++)
        {
                DBG_SERIAL.print("  Relay ");
                DBG_SERIAL.print(i + 1);
                DBG_SERIAL.print(" (Pin ");
                DBG_SERIAL.print(relayMappings[i].pin);
                DBG_SERIAL.print(") -> MIDI file index ");
                DBG_SERIAL.print(relayMappings[i].midiFileIndex);
                DBG_SERIAL.print(" (");
                DBG_SERIAL.print(relayMappings[i].description);
                DBG_SERIAL.println(")");
        }
}

void RelayController::triggerPulse(uint8_t solenoidIndex)
{
        if (solenoidIndex >= NUM_SOLENOIDS)
                return;

        // Only start a new pulse if the solenoid is idle
        if (solenoidStates[solenoidIndex] == PULSE_IDLE)
        {
                // Start the ON-OFF-ON pulse sequence
                setSolenoidON(solenoidPins[solenoidIndex]);
                solenoidStates[solenoidIndex] = PULSE_FIRST_HIGH;
                solenoidTimers[solenoidIndex] = millis();
                lastSolenoidActivation = millis(); // Track when any solenoid was last activated

                DEBUG("\nSolenoid ");
                DEBUG(solenoidIndex + 1);
                DEBUG(" pulse started (ON)");
        }
        else
        {
                DEBUG("\nSolenoid ");
                DEBUG(solenoidIndex + 1);
                DEBUG(" busy - pulse ignored");
        }
}

void RelayController::controlFromMIDI(uint8_t track, uint8_t velocity)
{
        // Map MIDI tracks to solenoids
        // Track 0 -> Solenoid 1
        // Track 1 -> Solenoid 2
        // Track 2 -> Solenoid 3

        if (track < NUM_SOLENOIDS && velocity > 0)
        {
                triggerPulse(track);
        }
}

bool RelayController::allSolenoidsInactive() const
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

bool RelayController::isSystemReadyForRetrigger() const
{
        uint32_t currentTime = millis();

        // Check if all solenoids are inactive
        if (!allSolenoidsInactive())
        {
                DBG_SERIAL.println("\nSystem not ready: solenoids active");
                return false;
        }

        // Check if enough time has passed since last solenoid activation
        uint32_t totalPulseTime = PULSE_HIGH_DURATION + PULSE_LOW_DURATION + PULSE_FINAL_HIGH_DURATION;
        if (lastSolenoidActivation != 0 &&
            (currentTime - lastSolenoidActivation) < (totalPulseTime + 200))
        {
                DBG_SERIAL.print("System not ready: waiting for pulse cooldown (");
                DBG_SERIAL.print((totalPulseTime + 200) - (currentTime - lastSolenoidActivation));
                DBG_SERIAL.println("ms remaining)");
                return false;
        }

        return true;
}

void RelayController::emergencyStop()
{
        DBG_SERIAL.println("EMERGENCY STOP - Forcing all solenoids OFF immediately");
        for (uint8_t i = 0; i < NUM_SOLENOIDS; i++)
        {
                // Force OFF state multiple times to ensure it takes
                for (uint8_t attempts = 0; attempts < 5; attempts++)
                {
                        setSolenoidOFF(solenoidPins[i]);
                        delayMicroseconds(100);
                }
                solenoidStates[i] = PULSE_IDLE;
                solenoidTimers[i] = 0;
        }

        // Reset activation timer
        lastSolenoidActivation = 0;

        // Verify all are OFF
        delay(10); // Allow pins to settle
        for (uint8_t i = 0; i < NUM_SOLENOIDS; i++)
        {
                if (!isSolenoidOFF(solenoidPins[i]))
                {
                        DBG_SERIAL.print("CRITICAL: Emergency stop failed for solenoid ");
                        DBG_SERIAL.print(i + 1);
                        DBG_SERIAL.println(" - manual intervention may be required!");
                }
        }
}

bool RelayController::verifyRestStates() const
{
        for (uint8_t i = 0; i < NUM_SOLENOIDS; i++)
        {
                if (!isSolenoidOFF(solenoidPins[i]))
                {
                        DBG_SERIAL.print("WARNING: Solenoid ");
                        DBG_SERIAL.print(i + 1);
                        DBG_SERIAL.println(" is not in rest state (OFF)");
                        return false;
                }
        }
        return true;
}

void RelayController::forceAllOff()
{
        DBG_SERIAL.println("Forcing all solenoids OFF");
        for (uint8_t i = 0; i < NUM_SOLENOIDS; i++)
        {
                setSolenoidOFF(solenoidPins[i]);
                solenoidStates[i] = PULSE_IDLE;
                solenoidTimers[i] = 0;
        }

        // Short delay to let pins settle
        delay(5);

        // Verify they're actually OFF
        if (!verifyRestStates())
        {
                DBG_SERIAL.println("WARNING: Some solenoids may not be OFF after forceAllOff()");
        }
        else
        {
                DBG_SERIAL.println("All solenoids confirmed OFF");
        }
}
