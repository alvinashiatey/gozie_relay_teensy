#include "midi_player.h"
#include "sd_card_manager.h"
#include <Audio.h>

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

// Static member definitions
MIDIPlayer *MIDIPlayer::instance = nullptr;

// Add these static members
const char *MIDIPlayer::midiFiles[MAX_MIDI_FILES] = MIDI_FILE_LIST;
uint8_t MIDIPlayer::activeMidiFileCount = 0;

MIDIPlayer::MIDIPlayer(SolenoidController *controller)
    : state(STATE_IDLE), currentTune(activeMidiFileCount), waitStartTime(0), lastEventTime(0), requestedFile(0), solenoidController(controller)
{
}

void MIDIPlayer::initialize()
{
        SMF.setMidiHandler(midiCallback);
        SMF.setSysexHandler(sysexCallback);
        SDCardManager::setupMIDIFile(SMF);
        setInstance(this);

        DBG_SERIAL.println("MIDI Player initialized");
}

void MIDIPlayer::initializeMIDI()
{
#if USE_MIDI
        Serial1.begin(MIDI_BAUD_RATE);
        DBG_SERIAL.println("MIDI output enabled on Serial1");
#else
        DBG_SERIAL.println("Debug mode - MIDI output disabled");
#endif
}

void MIDIPlayer::handlePlayback(bool isTriggered, bool isSystemReady, uint8_t selectedFile)
{
        // Debug output for troubleshooting
        static uint32_t lastDebugPrint = 0;
        uint32_t currentTime = millis();

        if ((currentTime - lastDebugPrint) > 3000 && isTriggered) // Print every 3 seconds when triggered
        {
                DBG_SERIAL.print("MIDI Player State: ");
                DBG_SERIAL.print(state);
                DBG_SERIAL.print(", Triggered: ");
                DBG_SERIAL.print(isTriggered);
                DBG_SERIAL.print(", SystemReady: ");
                DBG_SERIAL.print(isSystemReady);
                DBG_SERIAL.print(", Selected File: ");
                DBG_SERIAL.println(selectedFile);
                lastDebugPrint = currentTime;
        }

        switch (state)
        {
        case STATE_IDLE:
                // Wait for proximity trigger - only allow if system is ready
                if (isTriggered && isSystemReady)
                {
                        state = STATE_TRIGGERED;
                        requestedFile = selectedFile; // Store which file to play
                        DEBUGS("\nProximity detected - preparing to play");
                }
                break;

        case STATE_TRIGGERED:
                DBG_SERIAL.println("\nLoading requested song");

                if (loadSpecificSong(requestedFile))
                {
                        state = STATE_PLAYING;
                        lastEventTime = millis(); // Reset timing for new song
                        DBG_SERIAL.println("\nPLAYING");
                }
                else
                {
                        // Load failed, wait before retry
                        waitStartTime = millis();
                        state = STATE_COOLDOWN;
                        DBG_SERIAL.println("\nCOOLDOWN (load failed)");
                }
                break;

        case STATE_PLAYING:
                // Respect MIDI timing - only process events at the right time
                if (!SMF.isEOF())
                {
                        // The MD_MIDIFile library handles timing internally
                        // We just need to call getNextEvent() at regular intervals
                        // but not too frequently to avoid rushing
                        uint32_t currentTime = millis();
                        if ((currentTime - lastEventTime) >= 1) // Minimum 1ms between checks
                        {
                                if (SMF.getNextEvent())
                                {
                                        // Process MIDI events - solenoids controlled via midiCallback
                                        lastEventTime = currentTime;
                                }
                        }
                }
                else
                {
                        state = STATE_END;
                }
                break;

        case STATE_END:
                DBG_SERIAL.println("\nEND - Song finished");
                SMF.close();
                midiSilence();
                waitStartTime = millis();
                state = STATE_COOLDOWN;
                break;

        case STATE_COOLDOWN:
                // Wait for cooldown period AND ensure all solenoids are inactive
                if ((millis() - waitStartTime) >= WAIT_DELAY_MS && solenoidController->allInactive())
                {
                        state = STATE_IDLE;
                        DBG_SERIAL.println("\nReady for next trigger");
                }
                break;

        default:
                state = STATE_IDLE;
                break;
        }
}

bool MIDIPlayer::loadNextSong()
{
        currentTune++;
        if (currentTune >= activeMidiFileCount)
        {
                currentTune = 0;
        }

        DBG_SERIAL.print("\nLoading: ");
        DBG_SERIAL.print(midiFiles[currentTune]);

        int result = SMF.load(midiFiles[currentTune]);
        if (result != MD_MIDIFile::E_OK)
        {
                DBG_SERIAL.print(" - Load error: ");
                DBG_SERIAL.print(result);
                return false;
        }

        DBG_SERIAL.println(" - Success");

        // Display MIDI file information
        DBG_SERIAL.print("MIDI Format: ");
        DBG_SERIAL.println(SMF.getFormat());
        DBG_SERIAL.print("Number of tracks: ");
        DBG_SERIAL.println(SMF.getTrackCount());
        DBG_SERIAL.print("Ticks per quarter note: ");
        DBG_SERIAL.println(SMF.getTicksPerQuarterNote());

        // List track information
        listMIDITracks();

        return true;
}

bool MIDIPlayer::loadSpecificSong(uint8_t fileIndex)
{
        // Validate file index
        if (fileIndex >= activeMidiFileCount)
        {
                DBG_SERIAL.print("Invalid file index: ");
                DBG_SERIAL.print(fileIndex);
                DBG_SERIAL.print(" (max: ");
                DBG_SERIAL.print(activeMidiFileCount - 1);
                DBG_SERIAL.println(")");
                return false;
        }

        currentTune = fileIndex; // Set to specific file

        DBG_SERIAL.print("\nLoading specific file: ");
        DBG_SERIAL.print(midiFiles[currentTune]);
        DBG_SERIAL.print(" (index ");
        DBG_SERIAL.print(fileIndex);
        DBG_SERIAL.println(")");

        int result = SMF.load(midiFiles[currentTune]);
        if (result != MD_MIDIFile::E_OK)
        {
                DBG_SERIAL.print(" - Load error: ");
                DBG_SERIAL.print(result);
                return false;
        }

        DBG_SERIAL.println(" - Success");

        // Display MIDI file information
        DBG_SERIAL.print("MIDI Format: ");
        DBG_SERIAL.println(SMF.getFormat());
        DBG_SERIAL.print("Number of tracks: ");
        DBG_SERIAL.println(SMF.getTrackCount());
        DBG_SERIAL.print("Ticks per quarter note: ");
        DBG_SERIAL.println(SMF.getTicksPerQuarterNote());

        // List track information
        listMIDITracks();

        return true;
}

void MIDIPlayer::midiSilence()
{
        // Send "All Sound Off" on all MIDI channels
        midi_event silenceEvent;
        silenceEvent.size = 0;
        silenceEvent.data[silenceEvent.size++] = 0xB0; // Control Change
        silenceEvent.data[silenceEvent.size++] = 120;  // All Sound Off
        silenceEvent.data[silenceEvent.size++] = 0;    // Value

        for (silenceEvent.channel = 0; silenceEvent.channel < MIDI_CHANNELS; silenceEvent.channel++)
        {
                midiCallback(&silenceEvent);
        }

        DEBUG("\nMIDI silence sent");
}

void MIDIPlayer::listMIDITracks()
{
        DBG_SERIAL.println("MIDI Track Information:");

        uint16_t trackCount = SMF.getTrackCount();
        for (uint16_t i = 0; i < trackCount; i++)
        {
                DBG_SERIAL.print("  Track ");
                DBG_SERIAL.print(i);
                DBG_SERIAL.print(": ");

                // Map tracks to solenoids for user reference
                if (i < NUM_SOLENOIDS)
                {
                        DBG_SERIAL.print("-> Solenoid ");
                        DBG_SERIAL.print(i + 1);
                        DBG_SERIAL.print(" (Pin ");
                        DBG_SERIAL.print(i == 0 ? RELAY_PIN_1 : (i == 1 ? RELAY_PIN_2 : RELAY_PIN_3));
                        DBG_SERIAL.println(")");
                }
                else
                {
                        DBG_SERIAL.println("-> Not mapped to solenoid");
                }
        }
        DBG_SERIAL.println();
}

bool MIDIPlayer::isPlaying() const
{
        return (state == STATE_PLAYING || state == STATE_TRIGGERED);
}

void MIDIPlayer::setInstance(MIDIPlayer *inst)
{
        instance = inst;
}

void MIDIPlayer::midiCallback(midi_event *pev)
{
        if (!pev || !instance)
                return; // Safety check

#if USE_MIDI
        // Send MIDI data via Serial1 (hardware MIDI out)
        if ((pev->data[0] >= 0x80) && (pev->data[0] <= 0xEF))
        {
                Serial1.write(pev->data[0] | pev->channel);
                if (pev->size > 1)
                        Serial1.write(pev->data[1]);
                if (pev->size > 2)
                        Serial1.write(pev->data[2]);
        }
#endif

        // Control solenoids based on MIDI tracks and note events
        if ((pev->data[0] & 0xF0) == 0x90 && pev->size >= 3)
        { // Note On event
                uint8_t velocity = pev->data[2];
                if (velocity > 0)
                { // Actual note on (velocity > 0)
                        instance->solenoidController->controlFromMIDI(pev->track, velocity);
                }
        }

#if !USE_MIDI
        // Debug output
        DEBUG("\nT");
        DEBUG(pev->track);
        DEBUG(" Ch");
        DEBUG(pev->channel + 1);
        DEBUG(" Data:");
        for (uint8_t i = 0; i < pev->size; i++)
        {
                DEBUG(" ");
                DEBUGX(pev->data[i]);
        }
#endif
}

void MIDIPlayer::sysexCallback(sysex_event *pev)
{
        if (!pev)
                return; // Safety check

        // Most sysex events are ignored for this application
        DEBUG("\nSysEx T");
        DEBUG(pev->track);
        DEBUG(" Size:");
        DEBUG(pev->size);

#if !USE_MIDI
        DEBUG(" Data:");
        for (uint8_t i = 0; i < min(pev->size, (uint8_t)MAX_DEBUG_SYSEX_BYTES); i++)
        { // Limit output
                DEBUG(" ");
                DEBUGX(pev->data[i]);
        }
        if (pev->size > MAX_DEBUG_SYSEX_BYTES)
                DEBUG("...");
#endif
}

void MIDIPlayer::initializeMidiFileList()
{
        // Count non-empty file entries
        activeMidiFileCount = 0;
        for (uint8_t i = 0; i < MAX_MIDI_FILES; i++)
        {
                if (strlen(midiFiles[i]) > 0)
                {
                        activeMidiFileCount++;
                }
                else
                {
                        break; // Stop at first empty entry
                }
        }

        DBG_SERIAL.print("Loaded ");
        DBG_SERIAL.print(activeMidiFileCount);
        DBG_SERIAL.println(" MIDI files from configuration");

        // Print loaded files for verification
        for (uint8_t i = 0; i < activeMidiFileCount; i++)
        {
                DBG_SERIAL.print("  File ");
                DBG_SERIAL.print(i);
                DBG_SERIAL.print(": ");
                DBG_SERIAL.println(midiFiles[i]);
        }
}
