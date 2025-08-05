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
                relayInputStates[i] = HIGH; // Assuming active LOW relays
                lastDebounceTime[i] = 0;
        }

        // Initialize relay states
        for (uint8_t i = 0; i < NUM_RELAYS; i++)
        {
                relayPinStates[i] = PULSE_IDLE;
                relayTimers[i] = 0;
        }
}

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

                DBG_SERIAL.print("Relay input ");
                DBG_SERIAL.print(i + 1);
                DBG_SERIAL.print(" on pin ");
                DBG_SERIAL.print(relayPins[i]);
                DBG_SERIAL.println(" configured for start/stop trigger");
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

        DBG_SERIAL.println("Relay controller with note-triggered relay control initialized");
        printNoteToRelayConfiguration();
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

void RelayController::controlFromMIDINote(uint8_t note, uint8_t channel, uint8_t velocity)
{
        DBG_SERIAL.print("RelayController::controlFromMIDINote called - Note:");
        DBG_SERIAL.print(note);
        DBG_SERIAL.print(" Channel:");
        DBG_SERIAL.print(channel);
        DBG_SERIAL.print(" Velocity:");
        DBG_SERIAL.println(velocity);

        // Find matching note in our mapping
        bool noteFound = false;
        for (uint8_t i = 0; i < NUM_NOTE_MAPPINGS; i++)
        {
                DBG_SERIAL.print("Checking mapping ");
                DBG_SERIAL.print(i);
                DBG_SERIAL.print(": Note ");
                DBG_SERIAL.print(noteToRelayMappings[i].note);
                DBG_SERIAL.print(" Channel ");
                DBG_SERIAL.print(noteToRelayMappings[i].channel);
                DBG_SERIAL.print(" Pin ");
                DBG_SERIAL.println(noteToRelayMappings[i].relayPin);

                if (noteToRelayMappings[i].note == note &&
                    (noteToRelayMappings[i].channel == channel || noteToRelayMappings[i].channel == 255))
                {
                        noteFound = true;
                        DBG_SERIAL.println("MATCH FOUND!");

                        if (velocity > 0) // Note ON
                        {
                                // Find relay index from pin
                                for (uint8_t j = 0; j < NUM_RELAYS; j++)
                                {
                                        if (relayPins[j] == noteToRelayMappings[i].relayPin)
                                        {
                                                DBG_SERIAL.print("Triggering relay ");
                                                DBG_SERIAL.println(j + 1);
                                                triggerPulse(j);
                                                DBG_SERIAL.print("MIDI Note ");
                                                DBG_SERIAL.print(note);
                                                DBG_SERIAL.print(" (");
                                                DBG_SERIAL.print(noteToRelayMappings[i].description);
                                                DBG_SERIAL.print(") triggered relay ");
                                                DBG_SERIAL.println(j + 1);
                                                break;
                                        }
                                }
                        }
                        break;
                }
        }

        if (!noteFound)
        {
                DBG_SERIAL.print("No mapping found for MIDI note ");
                DBG_SERIAL.print(note);
                DBG_SERIAL.print(" on channel ");
                DBG_SERIAL.println(channel);
        }
}

void RelayController::printNoteToRelayConfiguration()
{
        DBG_SERIAL.println("MIDI Note to Relay Mapping:");
        DBG_SERIAL.print("Number of mappings: ");
        DBG_SERIAL.println(NUM_NOTE_MAPPINGS);

        for (uint8_t i = 0; i < NUM_NOTE_MAPPINGS; i++)
        {
                DBG_SERIAL.print("  Mapping ");
                DBG_SERIAL.print(i);
                DBG_SERIAL.print(": ");
                DBG_SERIAL.print(noteToRelayMappings[i].description);
                DBG_SERIAL.print(" (Note ");
                DBG_SERIAL.print(noteToRelayMappings[i].note);
                DBG_SERIAL.print(", Channel ");
                DBG_SERIAL.print(noteToRelayMappings[i].channel);
                DBG_SERIAL.print(", Pin ");
                DBG_SERIAL.print(noteToRelayMappings[i].relayPin);
                DBG_SERIAL.println(")");
        }

        DBG_SERIAL.println("Relay pins configuration:");
        for (uint8_t i = 0; i < NUM_RELAYS; i++)
        {
                DBG_SERIAL.print("  Relay ");
                DBG_SERIAL.print(i + 1);
                DBG_SERIAL.print(" uses pin ");
                DBG_SERIAL.println(relayPins[i]);
        }
}

uint8_t RelayController::checkForTriggeredRelay()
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

                        // Trigger on LOW (assuming active LOW relays)
                        if (currentState == LOW)
                        {
                                DBG_SERIAL.print("Relay ");
                                DBG_SERIAL.print(i + 1);
                                DBG_SERIAL.print(" triggered -> LEGACY MODE: returning file index ");
                                DBG_SERIAL.println(i);

                                // Also trigger the corresponding relay
                                if (i < NUM_RELAYS)
                                {
                                        triggerPulse(i);
                                        DBG_SERIAL.print("Triggered relay ");
                                        DBG_SERIAL.println(i + 1);
                                }

                                return i; // Return simple index for legacy compatibility
                        }
                }
        }

        return 255; // No trigger
}

void RelayController::printConfiguration()
{
        DBG_SERIAL.println("LEGACY: Relay Input Configuration (for start/stop triggers):");
        for (uint8_t i = 0; i < NUM_RELAY_MAPPINGS; i++)
        {
                DBG_SERIAL.print("  Relay Input ");
                DBG_SERIAL.print(i + 1);
                DBG_SERIAL.print(" (Pin ");
                DBG_SERIAL.print(relayPins[i]);
                DBG_SERIAL.println(") -> Start/Stop Trigger");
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
                // DBG_SERIAL.println("\nSystem not ready: relays active");
                return false;
        }

        // Check if enough time has passed since last relay activation
        uint32_t totalPulseTime = PULSE_HIGH_DURATION + PULSE_LOW_DURATION + PULSE_FINAL_HIGH_DURATION;
        if (lastRelayActivation != 0 &&
            (currentTime - lastRelayActivation) < (totalPulseTime + 200))
        {
                // DBG_SERIAL.print("System not ready: waiting for pulse cooldown (");
                // DBG_SERIAL.print((totalPulseTime + 200) - (currentTime - lastRelayActivation));
                // DBG_SERIAL.println("ms remaining)");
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
