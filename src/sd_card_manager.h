#ifndef SD_CARD_MANAGER_H
#define SD_CARD_MANAGER_H

#include <Arduino.h>
#include <SD.h>
#include "config.h"
#include "MD_MIDIFile.h"

class SDCardManager
{
public:
        static bool initialize();
        static void printFiles(File dir);
        static void printDirectory(File dir, int numTabs);
        static void setupMIDIFile(MD_MIDIFile &smf);
};

#endif // SD_CARD_MANAGER_H
