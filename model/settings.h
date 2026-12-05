#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdbool.h>
#include "course.h"

/* User preferences. Read by the view, saved to a text file. */
typedef struct {
    bool colorsEnabled; /* Timetable ve menülerde renk kullanılsın mı? */
    bool showAsciiArt; /* Açılış ekranında logo gösterilsin mi? */
    SortField defaultSort; /* Katalog ekranı hangi sırayla açılsın? */
    bool confirmDrop; /* Ders bırakırken onay sorulsun mu? */
    bool autoSave; /* Her değişiklikten sonra dosyaya kaydedilsin mi? */
} Settings;

/* Returns a Settings struct filled with default values.
   Used on first run and when the file is missing or broken. */
Settings defaultSettings(void);

/* Writes the settings to a text file, one line per setting.
   Returns false if the file cannot be opened. */
bool saveSettings(const Settings *settings, const char *path);

/* Fills settings from a text file. Starts from the defaults, so a
   missing line keeps its default value.
   Returns false if the file cannot be opened. */
bool loadSettings(Settings *settings, const char *path);

#endif