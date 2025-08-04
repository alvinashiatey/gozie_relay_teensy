#ifndef RELAY_CONTROLLER_H
#define RELAY_CONTROLLER_H

#include <Arduino.h>
#include "config.h"

class RelayController
{
private:
        RelayMapping relayMappings[NUM_RELAY_MAPPINGS];
        uint8_t relayStates[NUM_RELAY_MAPPINGS];
        uint32_t lastDebounceTime[NUM_RELAY_MAPPINGS];

        void loadRelayConfiguration();

public:
        RelayController();
        void initialize();
        void update();
        uint8_t checkForTriggeredRelay(); // Returns MIDI file index, or 255 if none triggered
        void printConfiguration();
};

#endif // RELAY_CONTROLLER_H
