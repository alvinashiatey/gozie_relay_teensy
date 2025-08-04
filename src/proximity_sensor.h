// In proximity_sensor.h

#ifndef PROXIMITY_SENSOR_H
#define PROXIMITY_SENSOR_H

#include <Arduino.h>
#include "config.h"

class ProximitySensor
{
public:
        ProximitySensor();
        void initialize();
        void update();
        bool getTriggeredState() const;
        void resetTrigger();
        bool canTrigger() const;
        bool shouldResetTrigger() const;

private:
        float measureDistance();

        bool isTriggered;
        uint32_t lastSensorCheck;
        uint32_t triggerTime;
        uint32_t lastDebugPrint;
}; // <--- MAKE SURE THIS CLOSING BRACE AND SEMICOLON ARE PRESENT!

#endif // PROXIMITY_SENSOR_H