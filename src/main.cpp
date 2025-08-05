/*
 * MIDI File Player for Teensy 4.1
 * Plays MIDI files from SD card with relay-triggered file selection
 * Relays control solenoids externally - Teensy only handles MIDI playback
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
#include "midi_player.h"
#include "sd_card_manager.h"
#include "proximity_sensor.h"
#include <Audio.h>
#include <Wire.h>

// Serial interface for debug output
#define DBG_SERIAL Serial

// Global objects
RelayController relayController;
ProximitySensor proximitySensor;
MIDIPlayer midiPlayer;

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
        proximitySensor.initialize();
        relayController.initialize();

        // Set relay controller reference for MIDI callbacks
        MIDIPlayer::setRelayController(&relayController);

        // Set master MIDI file
        MIDIPlayer::setMasterMidiFile(MASTER_MIDI_FILE);

        // Print configuration for verification
        relayController.printNoteToRelayConfiguration();

        // Setup MIDI file handling
        midiPlayer.initialize();

        DBG_SERIAL.println("MIDI Player with Note-Triggered Relays ready!");
}

void loop()
{
        // Update all systems
        proximitySensor.update();
        relayController.update();

        // Check for triggers
        bool proximityTriggered = proximitySensor.getTriggeredState();
        bool relayTriggered = relayController.checkForStartTrigger();
        bool isTriggered = proximityTriggered || relayTriggered;

        // Check system readiness
        bool isSystemReady = relayController.isSystemReadyForRetrigger();

        // Reset proximity trigger if cooldown has passed
        if (proximitySensor.shouldResetTrigger() && isSystemReady)
        {
                proximitySensor.resetTrigger();
        }

        // Handle playback (simplified - no file selection)
        midiPlayer.handlePlayback(isTriggered, isSystemReady);
}