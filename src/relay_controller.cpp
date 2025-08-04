#include "relay_controller.h"

#define DBG_SERIAL Serial

// Define the mapping of relay pins to MIDI file indices
const uint8_t RelayController::RELAY_TO_MIDI_MAP[NUM_SOLENOIDS] = {
    0, // RELAY_PIN_1 (pin 2) -> knocking.mid (index 0)
    1, // RELAY_PIN_2 (pin 3) -> knocking2.mid (index 1)
    2  // RELAY_PIN_3 (pin 4) -> knocking3.mid (index 2)
};

RelayController::RelayController() : relayDebounceTime(200)
{
        for (uint8_t i = 0; i < NUM_SOLENOIDS; i++)
        {
                relayStates[i] = false;
                lastRelayCheck[i] = 0;
        }
}

void RelayController::initialize()
{
        // Configure relay pins as inputs with pullup resistors
        // Assuming relays are connected to ground when activated
        const uint8_t relayPins[NUM_SOLENOIDS] = {RELAY_PIN_1, RELAY_PIN_2, RELAY_PIN_3};

        for (uint8_t i = 0; i < NUM_SOLENOIDS; i++)
        {
                pinMode(relayPins[i], INPUT_PULLUP);
                relayStates[i] = digitalRead(relayPins[i]);
        }

        DBG_SERIAL.println("Relay controller initialized");
        printRelayMIDIMapping();
}

void RelayController::update()
{
        // This function is called regularly to update relay states
        // The actual trigger detection happens in checkForTriggeredRelay()
}

uint8_t RelayController::checkForTriggeredRelay()
{
        const uint8_t relayPins[NUM_SOLENOIDS] = {RELAY_PIN_1, RELAY_PIN_2, RELAY_PIN_3};
        uint32_t currentTime = millis();

        for (uint8_t i = 0; i < NUM_SOLENOIDS; i++)
        {
                // Check if enough time has passed for debouncing
                if ((currentTime - lastRelayCheck[i]) > relayDebounceTime)
                {
                        bool currentState = digitalRead(relayPins[i]);

                        // Detect falling edge (relay activated - pin goes LOW)
                        if (relayStates[i] == HIGH && currentState == LOW)
                        {
                                relayStates[i] = currentState;
                                lastRelayCheck[i] = currentTime;

                                DBG_SERIAL.print("Relay ");
                                DBG_SERIAL.print(i + 1);
                                DBG_SERIAL.print(" (Pin ");
                                DBG_SERIAL.print(relayPins[i]);
                                DBG_SERIAL.print(") activated -> MIDI file index ");
                                DBG_SERIAL.println(RELAY_TO_MIDI_MAP[i]);

                                return RELAY_TO_MIDI_MAP[i]; // Return the MIDI file index
                        }

                        // Update state for rising edge (relay deactivated)
                        if (relayStates[i] == LOW && currentState == HIGH)
                        {
                                relayStates[i] = currentState;
                                lastRelayCheck[i] = currentTime;

                                DBG_SERIAL.print("Relay ");
                                DBG_SERIAL.print(i + 1);
                                DBG_SERIAL.println(" deactivated");
                        }
                }
        }

        return 255; // No relay triggered
}

void RelayController::printRelayMIDIMapping()
{
        DBG_SERIAL.println("Relay to MIDI File Mapping:");
        const uint8_t relayPins[NUM_SOLENOIDS] = {RELAY_PIN_1, RELAY_PIN_2, RELAY_PIN_3};
        const char *midiFiles[] = {"knocking.mid", "knocking2.mid", "knocking3.mid"};

        for (uint8_t i = 0; i < NUM_SOLENOIDS; i++)
        {
                DBG_SERIAL.print("  Relay ");
                DBG_SERIAL.print(i + 1);
                DBG_SERIAL.print(" (Pin ");
                DBG_SERIAL.print(relayPins[i]);
                DBG_SERIAL.print(") -> ");
                DBG_SERIAL.println(midiFiles[i]);
        }
        DBG_SERIAL.println();
}
