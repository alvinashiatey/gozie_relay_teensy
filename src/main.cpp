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
#include <Audio.h>
#include <Wire.h>

// Serial interface for debug output
#define DBG_SERIAL Serial

// Global objects
RelayController relayController;
SolenoidController solenoidController;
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

        // Initialize all modules
        midiPlayer.initializeMIDI();
        SDCardManager::initialize();
        relayController.initialize();
        solenoidController.initialize();

        // Setup MIDI file handling
        midiPlayer.initialize();

        DBG_SERIAL.println("MIDI Player with Relay Control ready!");
}

void loop()
{
        // Update all systems
        relayController.update();
        solenoidController.update();

        // Check for relay triggers
        uint8_t triggeredFile = relayController.checkForTriggeredRelay();
        bool isTriggered = (triggeredFile != 255);
        bool isSystemReady = solenoidController.isSystemReadyForRetrigger();

        // Handle playback with specific file selection
        midiPlayer.handlePlayback(isTriggered, isSystemReady, triggeredFile);
}