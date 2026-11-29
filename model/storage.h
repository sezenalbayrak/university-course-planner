#ifndef STORAGE_H
#define STORAGE_H

#include "student.h"

/* Ders kataloğu oluşturur, dosya açamazsa false döndürür. */
bool saveCatalogue(const Catalogue *catalogue, const char *path);


#endif