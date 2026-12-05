#include <stdio.h>
#include <string.h>

#include "settings.h"

/* Returns a Settings struct filled with default values.
   Used on first run and when the file is missing or broken. */
Settings defaultSettings(void) {
    Settings settings = {0};

    settings.colorsEnabled = true;
    settings.showAsciiArt = true;
    settings.defaultSort = SORT_BY_CODE;
    settings.confirmDrop = true;
    settings.autoSave = true;

    return settings;
}

/* Writes the settings to a text file, one line per setting.
   Returns false if the file cannot be opened. */
bool saveSettings(const Settings *settings, const char *path) {
    FILE *file = fopen(path, "w");

    if (file == NULL) {
    return false;
    }

    fprintf(file, "COLORS|%d\n", settings->colorsEnabled);
    fprintf(file, "ASCII_ART|%d\n", settings->showAsciiArt);
    fprintf(file, "DEFAULT_SORT|%d\n", settings->defaultSort);
    fprintf(file, "CONFIRM_DROP|%d\n", settings->confirmDrop);
    fprintf(file, "AUTO_SAVE|%d\n", settings->autoSave);

    fclose(file);
    return true;
}

/* Fills settings from a text file. Starts from the defaults, so a
   missing line keeps its default value.
   Returns false if the file cannot be opened. */
bool loadSettings(Settings *settings, const char *path) {
    *settings = defaultSettings();

    FILE *file = fopen(path, "r");

    if (file == NULL) {
    return false;
    }

    char line[256];

    while (fgets(line, sizeof(line), file) != NULL){
        line[strcspn(line, "\n")] = '\0';

        int value;

        if (strncmp(line, "COLORS|", 7) == 0){
            int count = sscanf(line, "COLORS|%d", &value);
            if (count == 1){
                settings->colorsEnabled = value != 0;
            }
        }

        else if (strncmp(line, "ASCII_ART|", 10) == 0){
            int count = sscanf(line, "ASCII_ART|%d", &value);
            if (count == 1){
                settings->showAsciiArt = value != 0;
            }
        }

        else if (strncmp(line, "DEFAULT_SORT|", 13) == 0){
            int count = sscanf(line, "DEFAULT_SORT|%d", &value);
            if (count == 1){
                if (value >= SORT_BY_CODE && value <= SORT_BY_ECTS){
                    settings->defaultSort = value;
                }
            }
        }

        else if (strncmp(line, "CONFIRM_DROP|", 13) == 0){
            int count = sscanf(line, "CONFIRM_DROP|%d", &value);
            if (count == 1){
                settings->confirmDrop = value != 0;
            }
        }

        else if (strncmp(line, "AUTO_SAVE|", 10) == 0){
            int count = sscanf(line, "AUTO_SAVE|%d", &value);
            if (count == 1){
                settings->autoSave = value != 0;
            }
        }

        /* Any other line (empty or unknown) is ignored */
    }
    /* Close the file and report success */
    fclose(file);
    return true;
}