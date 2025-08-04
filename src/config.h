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

// Solenoid Relay Configuration
#define RELAY_PIN_1 2 // Input pin for relay 1 -> knocking.mid
#define RELAY_PIN_2 3 // Input pin for relay 2 -> knocking2.mid
#define RELAY_PIN_3 4 // Input pin for relay 3 -> knocking3.mid
#define NUM_SOLENOIDS 3

// Solenoid Control Logic
// Set to true if solenoids are OFF when pin is HIGH, ON when pin is LOW (active low)
// Set to false if solenoids are OFF when pin is LOW, ON when pin is HIGH (active high)
#define SOLENOID_ACTIVE_LOW true

#define SOLENOID_PULSE_DURATION_MS 100 // Legacy - now using HIGH-LOW-HIGH pulse sequence
// New pulse timing defined in solenoid_controller.h:
// - First HIGH: 25ms
// - LOW: 15ms
// - Second HIGH: 25ms
// Total pulse duration: ~65ms (prevents overheating)

// Relay Input Configuration
#define RELAY_DEBOUNCE_MS 200 // Debounce time for relay inputs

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

// MIDI File Configuration
#define MAX_MIDI_FILES 8
#define MIDI_FILE_1 "knocking.mid"
#define MIDI_FILE_2 "knocking2.mid"
#define MIDI_FILE_3 "knocking3.mid"
#define MIDI_FILE_4 "silence.mid" // Add more as needed
#define MIDI_FILE_5 "song5.mid"
#define MIDI_FILE_6 "song6.mid"
#define MIDI_FILE_7 "song7.mid"
#define MIDI_FILE_8 "song8.mid"

// Relay Pin to MIDI File Mapping
typedef struct
{
        uint8_t pin;
        uint8_t midiFileIndex; // 0-based index into MIDI file array
        const char *description;
} RelayMapping;

#define NUM_RELAY_MAPPINGS 3
#define RELAY_MAPPINGS {                          \
    {RELAY_PIN_2, 0, "Relay 1 -> knocking.mid"},  \
    {RELAY_PIN_1, 1, "Relay 2 -> knocking2.mid"}, \
    {RELAY_PIN_3, 2, "Relay 3 -> knocking3.mid"}}

// MIDI File List (to be used in midi_player.cpp)
#define MIDI_FILE_LIST {                                \
    MIDI_FILE_1, MIDI_FILE_2, MIDI_FILE_3, MIDI_FILE_4, \
    MIDI_FILE_5, MIDI_FILE_6, MIDI_FILE_7, MIDI_FILE_8}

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
