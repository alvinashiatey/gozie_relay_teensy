#ifndef CONFIG_H
#define CONFIG_H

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
