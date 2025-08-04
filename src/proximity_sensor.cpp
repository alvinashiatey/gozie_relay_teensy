#include "proximity_sensor.h"

// Serial interface for debug output
#define DBG_SERIAL Serial

ProximitySensor::ProximitySensor()
    : isTriggered(false), lastSensorCheck(0), triggerTime(0), lastDebugPrint(0)
{
}

void ProximitySensor::initialize()
{
    // Initialize ultrasonic sensor pins
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    digitalWrite(TRIG_PIN, LOW);

    // Test sensor connectivity
    delay(100); // Allow pins to stabilize

    DBG_SERIAL.println("Testing ultrasonic sensor...");

    // Test a few readings
    for (int i = 0; i < 3; i++)
    {
        delay(100);
        float testDistance = measureDistance();
        DBG_SERIAL.print("Test reading ");
        DBG_SERIAL.print(i + 1);
        DBG_SERIAL.print(": ");
        DBG_SERIAL.print(testDistance);
        DBG_SERIAL.println(" inches");
    }

    DBG_SERIAL.println("Proximity sensor initialized");
    DBG_SERIAL.print("Trigger distance set to: ");
    DBG_SERIAL.print(DESIRED_DISTANCE_INCHES);
    DBG_SERIAL.println(" inches");
}

void ProximitySensor::update()
{
    uint32_t currentTime = millis();

    // Only check sensor at specified intervals
    if ((currentTime - lastSensorCheck) < SENSOR_CHECK_INTERVAL_MS)
    {
        return;
    }
    lastSensorCheck = currentTime;

    float distance = measureDistance();

    // Debug: Print distance readings periodically (every 2 seconds)
    if ((currentTime - lastDebugPrint) > 2000)
    {
        DBG_SERIAL.print("Proximity sensor - Distance: ");
        DBG_SERIAL.print(distance);
        DBG_SERIAL.print(" inches, Target: ");
        DBG_SERIAL.print(DESIRED_DISTANCE_INCHES);
        DBG_SERIAL.print(" inches, Triggered: ");
        DBG_SERIAL.println(isTriggered ? "YES" : "NO");
        lastDebugPrint = currentTime;
    }

    // Check for valid distance reading before processing
    if (distance >= 999.0)
    {
        // Invalid reading, skip this check
        DBG_SERIAL.println("Proximity sensor - Invalid reading, skipping");
        return;
    }

    // Check for proximity trigger
    if (distance <= DESIRED_DISTANCE_INCHES && !isTriggered)
    {
        isTriggered = true;
        triggerTime = currentTime;

        DBG_SERIAL.print("Proximity triggered! Distance: ");
        DBG_SERIAL.print(distance);
        DBG_SERIAL.println(" inches");
    }

    // Only reset trigger after cooldown period - let the main system handle readiness
    // This allows the MIDI player to process the trigger before it gets reset
}

float ProximitySensor::measureDistance()
{
    // Send ultrasonic pulse
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(5); // Increased delay for better stability
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    // Measure echo duration with timeout
    float duration = pulseIn(ECHO_PIN, HIGH, 30000); // 30ms timeout

    // Check for timeout or invalid reading
    if (duration == 0)
    {
        return 999.0; // Return a large distance to indicate error
    }

    // Convert to distance in inches
    // Formula: (duration * speed_of_sound) / 2 / conversion_factor
    // Speed of sound = 0.034 cm/µs, convert to inches: /2.54
    float distanceInches = (duration * 0.0133858); // Simplified: 0.034/2/2.54

    // Filter out unrealistic readings
    if (distanceInches < 0.5 || distanceInches > 400)
    {
        return 999.0; // Return error value
    }

    return distanceInches;
}

bool ProximitySensor::getTriggeredState() const
{
    return isTriggered;
}

void ProximitySensor::resetTrigger()
{
    isTriggered = false;
}

bool ProximitySensor::canTrigger() const
{
    return !isTriggered;
}

bool ProximitySensor::shouldResetTrigger() const
{
    return isTriggered && (millis() - triggerTime) > TRIGGER_COOLDOWN_MS;
}
