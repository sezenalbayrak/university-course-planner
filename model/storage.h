#ifndef STORAGE_H
#define STORAGE_H

#include "student.h"

/* Ders kataloğu oluşturur (text file), dosya açamazsa false döndürür. */
bool saveCatalogue(const Catalogue *catalogue, const char *path);

/* Bir text file'ına öğrenciyi kaydeder. */
bool saveStudent(const Student *s, const char *path);

/*Dosya satır satır okunur ve katalog yeniden oluşturulur. */
bool loadCatalogue(Catalogue *catalogue, const char *path);

/*Dosya satır satır okunur ve öğrenci yeniden oluşturulur. */
bool loadStudent(Student *s, const char *path);

/* Writes the student's weekly timetable as a readable text file:
   a header, then one line per registered group.
   Returns false if the file cannot be opened. */
bool exportTimetable(const Student *s, const Catalogue *catalogue, const char *path);

#endif