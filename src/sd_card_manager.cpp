#include "sd_card_manager.h"

#define DBG_SERIAL Serial

bool SDCardManager::initialize()
{
        while (!SD.begin(SD_CARD_PIN))
        {
                DBG_SERIAL.println("Unable to access SD card - retrying...");
                delay(SD_RETRY_DELAY_MS);
        }

        DBG_SERIAL.println("SD card initialized");

        // List files for debugging
        File root = SD.open("/");
        DBG_SERIAL.println("Files on SD card:");
        printFiles(root);
        root.close();

        return true;
}

void SDCardManager::printFiles(File dir)
{
        dir.rewindDirectory();

        while (true)
        {
                File entry = dir.openNextFile();
                if (!entry)
                        break;

                DBG_SERIAL.print("  ");
                DBG_SERIAL.print(entry.name());

                if (entry.isDirectory())
                {
                        DBG_SERIAL.println("/");
                }
                else
                {
                        DBG_SERIAL.print(" (");
                        DBG_SERIAL.print(entry.size());
                        DBG_SERIAL.println(" bytes)");
                }
                entry.close();
        }
}

void SDCardManager::printDirectory(File dir, int numTabs)
{
        while (true)
        {
                File entry = dir.openNextFile();
                if (!entry)
                        break;

                // Print indentation
                for (uint8_t i = 0; i < numTabs; i++)
                {
                        DBG_SERIAL.print("  ");
                }

                DBG_SERIAL.print(entry.name());

                if (entry.isDirectory())
                {
                        DBG_SERIAL.println("/");
                        printDirectory(entry, numTabs + 1);
                }
                else
                {
                        DBG_SERIAL.print(" (");
                        DBG_SERIAL.print(entry.size());
                        DBG_SERIAL.println(" bytes)");
                }
                entry.close();
        }
}

void SDCardManager::setupMIDIFile(MD_MIDIFile &smf)
{
        smf.begin(&(SdFat &)SD);
}
