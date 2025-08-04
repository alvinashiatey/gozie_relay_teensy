#include "relay_controller.h"

#define DBG_SERIAL Serial

RelayController::RelayController()
{
        for (uint8_t i = 0; i < NUM_RELAY_MAPPINGS; i++)
        {
                relayStates[i] = HIGH; // Assuming active LOW relays
                lastDebounceTime[i] = 0;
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

        DBG_SERIAL.println("Relay controller initialized");
        printConfiguration();
}

void RelayController::update()
{
        // This function is called regularly to update relay states
        // The actual trigger detection happens in checkForTriggeredRelay()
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
