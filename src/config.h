#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>

// Hardware Configuration
#define SD_CARD_PIN BUILTIN_SDCARD

// Ultrasonic Sensor Configuration
#define TRIG_PIN 18
#define ECHO_PIN 19
#define DESIRED_DISTANCE_INCHES 36.0
#define SENSOR_CHECK_INTERVAL_MS 100
#define TRIGGER_COOLDOWN_MS 5000

// Relay Input Configuration

#define RELAY_PIN_1 2 // Input pin for relay 1
#define RELAY_PIN_2 3 // Input pin for relay 2
#define RELAY_PIN_3 4 // Input pin for relay 3
#define RELAY_PIN_4 5 // Input pin for relay 4 (not used)
#define RELAY_PIN_5 6 // Input pin for relay 5 (not used)
#define RELAY_PIN_6 7 // Input pin for relay 6 (not used)

#define RELAY_DEBOUNCE_MS 200 // Debounce time for relay inputs

// Note: Solenoids are controlled by the relays themselves, not by the Teensy
// The Teensy only reads relay input states and plays MIDI files accordingly

// MIDI Configuration
#define USE_MIDI 1           // 1 = MIDI output, 0 = debug output
#define MIDI_BAUD_RATE 31250 // Standard MIDI baud rate
#define MIDI_CHANNELS 16     // Number of MIDI channels

// Audio Configuration
#define AUDIO_MEMORY_BLOCKS 50 // Audio memory allocation

// Serial Configuration
#define DEBUG_BAUD_RATE 115200  // Debug serial baud rate
#define SERIAL_TIMEOUT_MS 10000 // Serial connection timeout

// Timing Configuration
#define WAIT_DELAY_MS 2000    // Delay between songs (ms)
#define SD_RETRY_DELAY_MS 500 // Delay between SD card retry attempts

// File Configuration
#define MAX_FILENAME_LENGTH 64   // Maximum MIDI filename length
#define MAX_DEBUG_SYSEX_BYTES 16 // Maximum SysEx bytes to show in debug

// Single MIDI File Configuration
#define MASTER_MIDI_FILE "knocking.mid"

// MIDI Note to Relay Pin Mapping
typedef struct
{
    uint8_t note;            // MIDI note number (0-127)
    uint8_t relayPin;        // Physical relay output pin
    uint8_t channel;         // MIDI channel (0-15, optional filtering)
    const char *description; // Human-readable description
} NoteToRelayMapping;

#define NUM_NOTE_MAPPINGS 6
#define NOTE_TO_RELAY_MAPPINGS {                          \
    {44, RELAY_PIN_1, 0, "G#2 (MIDI 44) -> Relay Pin 1"}, \
    {47, RELAY_PIN_2, 0, "B2 (MIDI 47) -> Relay Pin 2"},  \
    {43, RELAY_PIN_3, 0, "G2 (MIDI 43) -> Relay Pin 3"},  \
    {45, RELAY_PIN_4, 0, "A2 (MIDI 45) -> Relay Pin 4"},  \
    {46, RELAY_PIN_5, 0, "A#2 (MIDI 46) -> Relay Pin 5"}, \
    {48, RELAY_PIN_6, 0, "C3 (MIDI 48) -> Relay Pin 6"}}

// MIDI Note Helper Definitions
#define MIDI_NOTE_C4 60 // Middle C
#define MIDI_NOTE_A3 57 // A below middle C
#define MIDI_NOTE_G2 43 // G2 (actually in the MIDI file)

// Trigger Mode Configuration
typedef enum
{
    TRIGGER_MODE_PROXIMITY,   // Proximity sensor starts/stops playback
    TRIGGER_MODE_RELAY_START, // Any relay input starts playback
    TRIGGER_MODE_CONTINUOUS   // Continuous playback, relays just control notes
} TriggerMode;

#define DEFAULT_TRIGGER_MODE TRIGGER_MODE_PROXIMITY

// Relay Input Configuration (now used for start/stop triggers)
// Any relay can trigger playback start
#define RELAY_TRIGGER_ANY true // true = any relay starts playback, false = specific relay mapping

// Legacy support structure (for backward compatibility during migration)
typedef struct
{
    uint8_t pin;
    uint8_t midiFileIndex; // 0-based index into MIDI file array
    const char *description;
} RelayMapping;

#define NUM_RELAY_MAPPINGS 3

// Error Codes
enum ErrorCode
{
    ERROR_NONE = 0,
    ERROR_SD_INIT_FAILED,
    ERROR_MIDI_FILE_LOAD_FAILED,
    ERROR_MIDI_FILE_CORRUPT,
    ERROR_NO_FILES_FOUND
};

#endif // CONFIG_H
