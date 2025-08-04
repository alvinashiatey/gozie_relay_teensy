#ifndef MIDI_PLAYER_H
#define MIDI_PLAYER_H

#include <Arduino.h>
#include "config.h"
#include "MD_MIDIFile.h"
#include "solenoid_controller.h"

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
        uint16_t currentTune;
        uint32_t waitStartTime;
        uint32_t lastEventTime; // Track timing for proper playback speed
        uint8_t requestedFile;  // Which file was requested to play
        SolenoidController *solenoidController;

        // Remove hardcoded TUNE_LIST
        static const char *midiFiles[MAX_MIDI_FILES];
        static uint8_t activeMidiFileCount;

        void midiSilence();
        bool loadNextSong();
        void loadConfiguration();

public:
        MIDIPlayer(SolenoidController *controller);
        void initialize();
        void initializeMIDI();
        void handlePlayback(bool isTriggered, bool isSystemReady, uint8_t selectedFile = 0);
        bool isPlaying() const;
        void listMIDITracks();                    // List available tracks in current MIDI file
        bool loadSpecificSong(uint8_t fileIndex); // Load a specific MIDI file by index
        static void initializeMidiFileList();     // Initialize MIDI file configuration

        // Static callback functions
        static void midiCallback(midi_event *pev);
        static void sysexCallback(sysex_event *pev);

        // Set static instance for callbacks
        static void setInstance(MIDIPlayer *instance);

private:
        static MIDIPlayer *instance;
};

#endif // MIDI_PLAYER_H
