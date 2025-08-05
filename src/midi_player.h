#ifndef MIDI_PLAYER_H
#define MIDI_PLAYER_H

#include <Arduino.h>
#include "config.h"
#include "MD_MIDIFile.h"

// Forward declaration
class RelayController;

// State machine for playback
enum PlaybackState
{
        STATE_IDLE,
        STATE_TRIGGERED,
        STATE_PLAYING,
        STATE_END,
        STATE_COOLDOWN
};

class MIDIPlayer
{
private:
        MD_MIDIFile SMF;
        PlaybackState state;
        uint32_t waitStartTime;
        uint32_t lastEventTime; // Track timing for proper playback speed

        // Single file support - remove multi-file complexity
        static const char* masterMidiFile;
        static class RelayController *relayController; // Reference to relay controller for solenoid control

        void midiSilence();
        bool loadMasterSong();  // Replace loadNextSong/loadSpecificSong

public:
        MIDIPlayer();
        void initialize();
        void initializeMIDI();

        // Simplified playback - no file selection needed
        void handlePlayback(bool isTriggered, bool isSystemReady);

        bool isPlaying() const;
        void listMIDITracks();                                       // List available tracks in current MIDI file
        void analyzeMidiFileNotes(); // NEW: Analyze and log all notes in MIDI file

        // Static setup methods
        static void setRelayController(RelayController *controller); // Set relay controller reference
        static void setMasterMidiFile(const char* filename);

        // Legacy methods (for backward compatibility during migration)
        void handlePlayback(bool isTriggered, bool isSystemReady, uint8_t selectedFile); // LEGACY: overload with file selection
        bool loadSpecificSong(uint8_t fileIndex);                    // LEGACY: Load a specific MIDI file by index
        static void initializeMidiFileList();                        // LEGACY: Initialize MIDI file configuration

        // Static callback functions
        static void midiCallback(midi_event *pev);
        static void sysexCallback(sysex_event *pev);

        // Set static instance for callbacks
        static void setInstance(MIDIPlayer *instance);

private:
        static MIDIPlayer *instance;
};

#endif // MIDI_PLAYER_H
