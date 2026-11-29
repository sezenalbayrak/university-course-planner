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

#endif