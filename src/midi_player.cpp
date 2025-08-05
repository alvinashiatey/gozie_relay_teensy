#include "midi_player.h"
#include "relay_controller.h"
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
RelayController *MIDIPlayer::relayController = nullptr;
const char *MIDIPlayer::masterMidiFile = MASTER_MIDI_FILE;

MIDIPlayer::MIDIPlayer()
    : state(STATE_IDLE), waitStartTime(0), lastEventTime(0)
{
}

void MIDIPlayer::initialize()
{
        SMF.setMidiHandler(midiCallback);
        SMF.setSysexHandler(sysexCallback);
        SDCardManager::setupMIDIFile(SMF);
        setInstance(this);

        DBG_SERIAL.print("MIDI Player initialized with master file: ");
        DBG_SERIAL.println(masterMidiFile);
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

void MIDIPlayer::handlePlayback(bool isTriggered, bool isSystemReady)
{
        switch (state)
        {
        case STATE_IDLE:
                if (isTriggered && isSystemReady)
                {
                        state = STATE_TRIGGERED;
                        DEBUGS("\nPlayback triggered - loading master song");
                }
                break;

        case STATE_TRIGGERED:
                if (loadMasterSong())
                {
                        state = STATE_PLAYING;
                        lastEventTime = millis();
                        DBG_SERIAL.println("\nPLAYING MASTER SONG");
                }
                else
                {
                        waitStartTime = millis();
                        state = STATE_COOLDOWN;
                        DBG_SERIAL.println("\nCOOLDOWN (load failed)");
                }
                break;

        case STATE_PLAYING:
                // Same event processing logic
                if (!SMF.isEOF())
                {
                        uint32_t currentTime = millis();
                        if ((currentTime - lastEventTime) >= 1)
                        {
                                if (SMF.getNextEvent())
                                {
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
                if ((millis() - waitStartTime) >= WAIT_DELAY_MS)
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

void MIDIPlayer::handlePlayback(bool isTriggered, bool isSystemReady, uint8_t selectedFile)
{
        // Legacy overload - redirect to new simplified method
        // selectedFile parameter is ignored in new system
        DBG_SERIAL.println("LEGACY: Using file-based playback method - redirecting to note-based system");
        handlePlayback(isTriggered, isSystemReady);
}

bool MIDIPlayer::loadMasterSong()
{
        DBG_SERIAL.print("\nLoading master song: ");
        DBG_SERIAL.println(masterMidiFile);

        int result = SMF.load(masterMidiFile);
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

        // Show note analysis instructions
        analyzeMidiFileNotes();

        return true;
}

bool MIDIPlayer::loadSpecificSong(uint8_t fileIndex)
{
        // LEGACY method - redirect to loadMasterSong regardless of fileIndex
        DBG_SERIAL.print("LEGACY: loadSpecificSong called with index ");
        DBG_SERIAL.print(fileIndex);
        DBG_SERIAL.println(" - using loadMasterSong instead");
        return loadMasterSong();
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

                // Map tracks to note-based relay control
                DBG_SERIAL.println("-> Note-based relay control (see note mappings)");
        }
        DBG_SERIAL.println();
}

void MIDIPlayer::analyzeMidiFileNotes()
{
        DBG_SERIAL.println("=== NOTE ANALYSIS INSTRUCTIONS ===");
        DBG_SERIAL.println("Watch the console during playback for:");
        DBG_SERIAL.println("'NOTE ON detected - Note:XX' messages");
        DBG_SERIAL.println("");
        DBG_SERIAL.println("To update your relay mappings, look for the note numbers");
        DBG_SERIAL.println("and update config.h with the actual notes in your MIDI file.");
        DBG_SERIAL.println("===================================");
}

bool MIDIPlayer::isPlaying() const
{
        return (state == STATE_PLAYING || state == STATE_TRIGGERED);
}

void MIDIPlayer::setInstance(MIDIPlayer *inst)
{
        instance = inst;
}

void MIDIPlayer::setRelayController(RelayController *controller)
{
        relayController = controller;
}

void MIDIPlayer::setMasterMidiFile(const char *filename)
{
        masterMidiFile = filename;
        DBG_SERIAL.print("Master MIDI file set to: ");
        DBG_SERIAL.println(masterMidiFile);
}

void MIDIPlayer::midiCallback(midi_event *pev)
{
        if (!pev || !instance)
                return; // Safety check

        // Enhanced debug logging - always log MIDI events during playback for debugging
        DBG_SERIAL.print("MIDI Event - Ch:");
        DBG_SERIAL.print(pev->channel + 1);
        DBG_SERIAL.print(" Status:0x");
        DBG_SERIAL.print(pev->data[0], HEX);
        DBG_SERIAL.print(" Size:");
        DBG_SERIAL.print(pev->size);

        if (pev->size >= 2)
        {
                DBG_SERIAL.print(" Data1:");
                DBG_SERIAL.print(pev->data[1]);
        }
        if (pev->size >= 3)
        {
                DBG_SERIAL.print(" Data2:");
                DBG_SERIAL.print(pev->data[2]);
        }
        DBG_SERIAL.println();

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

        // Check for Note On events (0x90 = Note On)
        if ((pev->data[0] & 0xF0) == 0x90 && pev->size >= 3)
        {
                uint8_t note = pev->data[1];
                uint8_t velocity = pev->data[2];

                DBG_SERIAL.print("*** NOTE ON DETECTED ***");
                DBG_SERIAL.print(" Note:");
                DBG_SERIAL.print(note);
                DBG_SERIAL.print(" Velocity:");
                DBG_SERIAL.print(velocity);
                DBG_SERIAL.print(" Channel:");
                DBG_SERIAL.print(pev->channel);

                // Convert to note name for easier understanding
                const char *noteNames[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
                int octave = (note / 12) - 1;
                int noteInOctave = note % 12;
                DBG_SERIAL.print(" (");
                DBG_SERIAL.print(noteNames[noteInOctave]);
                DBG_SERIAL.print(octave);
                DBG_SERIAL.println(")");

                // NEW: Control relays based on specific MIDI notes
                if (relayController && velocity > 0)
                {
                        DBG_SERIAL.println("Passing to relay controller...");
                        relayController->controlFromMIDINote(note, pev->channel, velocity);
                }
                else if (!relayController)
                {
                        DBG_SERIAL.println("WARNING: relayController is null!");
                }
        }
        else
        {
                // Log other event types for debugging
                uint8_t eventType = pev->data[0] & 0xF0;
                switch (eventType)
                {
                case 0x80:
                        DBG_SERIAL.println("Event: Note OFF");
                        break;
                case 0xA0:
                        DBG_SERIAL.println("Event: Aftertouch");
                        break;
                case 0xB0:
                        DBG_SERIAL.println("Event: Control Change");
                        break;
                case 0xC0:
                        DBG_SERIAL.println("Event: Program Change");
                        break;
                case 0xD0:
                        DBG_SERIAL.println("Event: Channel Pressure");
                        break;
                case 0xE0:
                        DBG_SERIAL.println("Event: Pitch Bend");
                        break;
                default:
                        DBG_SERIAL.println("Event: Other/System");
                        break;
                }
        }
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
        // LEGACY method - now just prints a message
        DBG_SERIAL.println("LEGACY: initializeMidiFileList called - note-based system doesn't use file lists");
        DBG_SERIAL.print("Using master file: ");
        DBG_SERIAL.println(masterMidiFile);
}
