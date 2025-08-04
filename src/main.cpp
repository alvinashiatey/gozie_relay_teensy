/*
 * MIDI File Player for Teensy 4.1
 * Plays MIDI files from SD card with relay-triggered file selection
 * and controls solenoids with HIGH-LOW-HIGH pulse pattern to prevent overheating
 *
 * Hardware Requirements:
 * - Teensy 4.1
 * - SD Card with MIDI files
 * - Audio shield (optional)
 * - MIDI output via Serial1 or USB MIDI
 * - Relay inputs on pins 2, 3, 4
 */

#include "config.h"
#include "relay_controller.h"
#include "solenoid_controller.h"
#include "midi_player.h"
#include "sd_card_manager.h"
#include "proximity_sensor.h"
#include <Audio.h>
#include <Wire.h>

// Serial interface for debug output
#define DBG_SERIAL Serial

// Global objects
RelayController relayController;
SolenoidController solenoidController;
ProximitySensor proximitySensor;
MIDIPlayer midiPlayer(&solenoidController);

void initializeHardware()
{
        DBG_SERIAL.begin(DEBUG_BAUD_RATE);

        // Wait for serial connection with timeout
        unsigned long startTime = millis();
        while (!DBG_SERIAL && (millis() - startTime) < SERIAL_TIMEOUT_MS)
        {
                // Wait for serial or timeout
        }

        AudioMemory(AUDIO_MEMORY_BLOCKS);
        DBG_SERIAL.println("Hardware initialized");
}

void setup()
{
        initializeHardware();

        // Initialize MIDI file configuration first
        MIDIPlayer::initializeMidiFileList();

        // Initialize all modules
        midiPlayer.initializeMIDI();
        SDCardManager::initialize();
        proximitySensor.initialize();
        relayController.initialize();
        solenoidController.initialize();

        // Print configuration for verification
        relayController.printConfiguration();

        // Setup MIDI file handling
        midiPlayer.initialize();

        // Final safety check
        if (!solenoidController.verifyRestStates())
        {
                DBG_SERIAL.println("ERROR: Solenoids not in proper rest state");
                solenoidController.emergencyStop();
        }

        DBG_SERIAL.println("MIDI Player with Configurable Relay Control ready!");
}

void loop()
{
        static uint32_t lastSafetyCheck = 0;
        uint32_t currentTime = millis();

        // Update all systems
        proximitySensor.update();
        relayController.update();
        solenoidController.update();

        // Periodic safety check every 5 seconds to force solenoids OFF if needed
        if (currentTime - lastSafetyCheck > 5000)
        {
                if (!solenoidController.verifyRestStates())
                {
                        DBG_SERIAL.println("MAIN LOOP SAFETY: Forcing all solenoids OFF");
                        solenoidController.forceAllOff();
                }
                lastSafetyCheck = currentTime;
        }

        // Check for proximity sensor trigger
        bool proximityTriggered = proximitySensor.getTriggeredState();

        // Check for relay triggers (takes priority over proximity)
        uint8_t triggeredFile = relayController.checkForTriggeredRelay();
        bool relayTriggered = (triggeredFile != 255);

        // Determine trigger source and file to play
        bool isTriggered = relayTriggered || proximityTriggered;
        uint8_t selectedFile = relayTriggered ? triggeredFile : 0; // Default to first file for proximity

        bool isSystemReady = solenoidController.isSystemReadyForRetrigger();

        // Reset proximity trigger if system is ready and cooldown has passed
        if (proximitySensor.shouldResetTrigger() && isSystemReady)
        {
                proximitySensor.resetTrigger();
        }

        // Handle playback with specific file selection
        midiPlayer.handlePlayback(isTriggered, isSystemReady, selectedFile);
}