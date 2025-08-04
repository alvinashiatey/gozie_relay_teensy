#ifndef RELAY_CONTROLLER_H
#define RELAY_CONTROLLER_H

#include <Arduino.h>
#include "config.h"

class RelayController
{
private:
        bool relayStates[NUM_SOLENOIDS];
        uint32_t lastRelayCheck[NUM_SOLENOIDS];
        uint32_t relayDebounceTime;

        // Mapping of relay pins to MIDI file indices
        static const uint8_t RELAY_TO_MIDI_MAP[NUM_SOLENOIDS];

public:
        RelayController();
        void initialize();
        void update();
        uint8_t checkForTriggeredRelay(); // Returns MIDI file index, or 255 if none triggered
        void printRelayMIDIMapping();
};

#endif // RELAY_CONTROLLER_H
