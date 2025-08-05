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

// Helper functions for relay control logic
void RelayController::setRelayON(uint8_t pin)
{
        if (RELAY_ACTIVE_LOW)
        {
                digitalWrite(pin, LOW); // Active low: LOW = ON
        }
        else
        {
                digitalWrite(pin, HIGH); // Active high: HIGH = ON
        }
}

void RelayController::setRelayOFF(uint8_t pin)
{
        if (RELAY_ACTIVE_LOW)
        {
                digitalWrite(pin, HIGH); // Active low: HIGH = OFF
        }
        else
        {
                digitalWrite(pin, LOW); // Active high: LOW = OFF
        }
}

bool RelayController::isRelayOFF(uint8_t pin) const
{
        if (RELAY_ACTIVE_LOW)
        {
                return digitalRead(pin) == HIGH; // Active low: HIGH = OFF
        }
        else
        {
                return digitalRead(pin) == LOW; // Active high: LOW = OFF
        }
}

RelayController::RelayController() : lastRelayActivation(0)
{
        for (uint8_t i = 0; i < NUM_RELAY_MAPPINGS; i++)
        {
                relayStates[i] = HIGH; // Assuming active LOW relays
                lastDebounceTime[i] = 0;
        }

        // Initialize relay states
        for (uint8_t i = 0; i < NUM_RELAYS; i++)
        {
                relayPinStates[i] = PULSE_IDLE;
                relayTimers[i] = 0;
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

        // Initialize relay pins as outputs
        for (uint8_t i = 0; i < NUM_RELAYS; i++)
        {
                pinMode(relayPins[i], OUTPUT);
                setRelayOFF(relayPins[i]); // Ensure OFF state using proper logic
                relayPinStates[i] = PULSE_IDLE;
                relayTimers[i] = 0;
        }

        DBG_SERIAL.print("relays initialized - all set to OFF (");
        DBG_SERIAL.print(RELAY_ACTIVE_LOW ? "ACTIVE_LOW" : "ACTIVE_HIGH");
        DBG_SERIAL.println(" logic)");

        // Show pin mapping for clarity
        DBG_SERIAL.println("relay Output Pin Mapping:");
        for (uint8_t i = 0; i < NUM_RELAYS; i++)
        {
                DBG_SERIAL.print("  relay ");
                DBG_SERIAL.print(i + 1);
                DBG_SERIAL.print(" -> Output Pin ");
                DBG_SERIAL.println(relayPins[i]);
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

        DBG_SERIAL.println("Relay controller with relay control initialized");
        printConfiguration();
}

void RelayController::update()
{
        // Update relay pulse sequences
        updateRelays();
}

void RelayController::updateRelays()
{
        uint32_t currentTime = millis();
        static uint32_t lastSafetyCheck = 0;

        // Periodic safety check every 1 second to ensure all idle relays are OFF
        if (currentTime - lastSafetyCheck > 1000)
        {
                for (uint8_t i = 0; i < NUM_RELAYS; i++)
                {
                        if (relayPinStates[i] == PULSE_IDLE && !isRelayOFF(relayPins[i]))
                        {
                                setRelayOFF(relayPins[i]);
                                DBG_SERIAL.print("PERIODIC SAFETY: Forced relay ");
                                DBG_SERIAL.print(i + 1);
                                DBG_SERIAL.println(" OFF");
                        }
                }
                lastSafetyCheck = currentTime;
        }

        // Update pulse sequence for each relay
        for (uint8_t i = 0; i < NUM_RELAYS; i++)
        {
                uint32_t elapsedTime = currentTime - relayTimers[i];

                switch (relayPinStates[i])
                {
                case PULSE_FIRST_HIGH:
                        if (elapsedTime >= PULSE_HIGH_DURATION)
                        {
                                // Transition to LOW phase
                                setRelayOFF(relayPins[i]);
                                relayPinStates[i] = PULSE_LOW;
                                relayTimers[i] = currentTime;

                                DEBUG("\nrelay ");
                                DEBUG(i + 1);
                                DEBUG(" -> OFF (middle)");
                        }
                        break;

                case PULSE_LOW:
                        if (elapsedTime >= PULSE_LOW_DURATION)
                        {
                                // Transition to second HIGH phase
                                setRelayON(relayPins[i]);
                                relayPinStates[i] = PULSE_SECOND_HIGH;
                                relayTimers[i] = currentTime;

                                DEBUG("\nrelay ");
                                DEBUG(i + 1);
                                DEBUG(" -> ON (2nd)");
                        }
                        break;

                case PULSE_SECOND_HIGH:
                        if (elapsedTime >= PULSE_FINAL_HIGH_DURATION)
                        {
                                // Complete the pulse sequence - ENSURE OFF STATE
                                setRelayOFF(relayPins[i]);
                                relayPinStates[i] = PULSE_IDLE;

                                // Double-check the pin is actually OFF with multiple attempts
                                delayMicroseconds(100); // Brief delay for pin to settle
                                for (uint8_t attempts = 0; attempts < 3; attempts++)
                                {
                                        if (!isRelayOFF(relayPins[i]))
                                        {
                                                setRelayOFF(relayPins[i]);
                                                delayMicroseconds(50);
                                                DBG_SERIAL.print("WARNING: relay ");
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

                                DEBUG("\nrelay ");
                                DEBUG(i + 1);
                                DEBUG(" pulse complete - verified OFF");

                                // Final verification
                                if (!isRelayOFF(relayPins[i]))
                                {
                                        DBG_SERIAL.print("CRITICAL: relay ");
                                        DBG_SERIAL.print(i + 1);
                                        DBG_SERIAL.println(" FAILED to turn OFF - potential overheating risk!");
                                }
                        }
                        break;

                case PULSE_IDLE:
                default:
                        // Ensure relay is OFF when idle - safety check
                        if (!isRelayOFF(relayPins[i]))
                        {
                                setRelayOFF(relayPins[i]);
                                DBG_SERIAL.print("SAFETY: Forced relay ");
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

                                // Also trigger the corresponding relay
                                if (i < NUM_RELAYS)
                                {
                                        triggerPulse(i);
                                        DBG_SERIAL.print("Triggered relay ");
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

void RelayController::triggerPulse(uint8_t relayIndex)
{
        if (relayIndex >= NUM_RELAYS)
                return;

        // Only start a new pulse if the relay is idle
        if (relayPinStates[relayIndex] == PULSE_IDLE)
        {
                // Start the ON-OFF-ON pulse sequence
                setRelayON(relayPins[relayIndex]);
                relayPinStates[relayIndex] = PULSE_FIRST_HIGH;
                relayTimers[relayIndex] = millis();
                lastRelayActivation = millis(); // Track when any relay was last activated

                DEBUG("\nrelay ");
                DEBUG(relayIndex + 1);
                DEBUG(" pulse started (ON)");
        }
        else
        {
                DEBUG("\nrelay ");
                DEBUG(relayIndex + 1);
                DEBUG(" busy - pulse ignored");
        }
}

void RelayController::controlFromMIDI(uint8_t track, uint8_t velocity)
{
        // Map MIDI tracks to relays
        // Track 0 -> relay 1
        // Track 1 -> relay 2
        // Track 2 -> relay 3

        if (track < NUM_RELAYS && velocity > 0)
        {
                triggerPulse(track);
        }
}

bool RelayController::allRelaysInactive() const
{
        for (uint8_t i = 0; i < NUM_RELAYS; i++)
        {
                if (relayPinStates[i] != PULSE_IDLE)
                {
                        return false;
                }
        }
        return true;
}

bool RelayController::isSystemReadyForRetrigger() const
{
        uint32_t currentTime = millis();

        // Check if all relays are inactive
        if (!allRelaysInactive())
        {
                DBG_SERIAL.println("\nSystem not ready: relays active");
                return false;
        }

        // Check if enough time has passed since last relay activation
        uint32_t totalPulseTime = PULSE_HIGH_DURATION + PULSE_LOW_DURATION + PULSE_FINAL_HIGH_DURATION;
        if (lastRelayActivation != 0 &&
            (currentTime - lastRelayActivation) < (totalPulseTime + 200))
        {
                DBG_SERIAL.print("System not ready: waiting for pulse cooldown (");
                DBG_SERIAL.print((totalPulseTime + 200) - (currentTime - lastRelayActivation));
                DBG_SERIAL.println("ms remaining)");
                return false;
        }

        return true;
}

void RelayController::emergencyStop()
{
        DBG_SERIAL.println("EMERGENCY STOP - Forcing all relays OFF immediately");
        for (uint8_t i = 0; i < NUM_RELAYS; i++)
        {
                // Force OFF state multiple times to ensure it takes
                for (uint8_t attempts = 0; attempts < 5; attempts++)
                {
                        setRelayOFF(relayPins[i]);
                        delayMicroseconds(100);
                }
                relayPinStates[i] = PULSE_IDLE;
                relayTimers[i] = 0;
        }

        // Reset activation timer
        lastRelayActivation = 0;

        // Verify all are OFF
        delay(10); // Allow pins to settle
        for (uint8_t i = 0; i < NUM_RELAYS; i++)
        {
                if (!isRelayOFF(relayPins[i]))
                {
                        DBG_SERIAL.print("CRITICAL: Emergency stop failed for relay ");
                        DBG_SERIAL.print(i + 1);
                        DBG_SERIAL.println(" - manual intervention may be required!");
                }
        }
}

bool RelayController::verifyRestStates() const
{
        for (uint8_t i = 0; i < NUM_RELAYS; i++)
        {
                if (!isRelayOFF(relayPins[i]))
                {
                        DBG_SERIAL.print("WARNING: relay ");
                        DBG_SERIAL.print(i + 1);
                        DBG_SERIAL.println(" is not in rest state (OFF)");
                        return false;
                }
        }
        return true;
}

void RelayController::forceAllOff()
{
        DBG_SERIAL.println("Forcing all relays OFF");
        for (uint8_t i = 0; i < NUM_RELAYS; i++)
        {
                setRelayOFF(relayPins[i]);
                relayPinStates[i] = PULSE_IDLE;
                relayTimers[i] = 0;
        }

        // Short delay to let pins settle
        delay(5);

        // Verify they're actually OFF
        if (!verifyRestStates())
        {
                DBG_SERIAL.println("WARNING: Some relays may not be OFF after forceAllOff()");
        }
        else
        {
                DBG_SERIAL.println("All relays confirmed OFF");
        }
}
