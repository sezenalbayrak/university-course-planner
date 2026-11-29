#include <stdio.h>
#include "storage.h"

/* Ders kataloğu oluşturur, dosya açamazsa false döndürür. */
bool saveCatalogue(const Catalogue *catalogue, const char *path) {
    FILE *file = fopen(path, "w");

    if (file == NULL) {
    return false;
    }

    for (int i = 0; i < catalogue->courseCount; i++){
        fprintf(file, "\n\n");
        const Course *course = &catalogue->courses[i];
        fprintf(file, "COURSE|%s|%s|%d|%d|%s\n", course->code, course->name, course->ects, course->type, course->teacher);
        
        for(int j = 0; j < course->prereqCount; j++){
            fprintf(file, "PREREQ|%s\n", course->prereq[j]);
        }

        for (int k = 0; k < course->groupCount; k++){
            fprintf(file, "\n");
            const Group *group = &catalogue->courses[i].groups[k];
            fprintf(file, "GROUP|%s|%d|%d|%d\n",group->name, group->type, group->quota, group->stuCount);

            for (int n = 0; n < group->timeSlotCount; n++){
                const TimeSlot *timeSlot = &catalogue->courses[i].groups[k].timeSlots[n];
                char startTime[TIME_TEXT_LENGTH], endTime[TIME_TEXT_LENGTH];
                formatTime(timeSlot->startTime, startTime);
                formatTime(timeSlot->endTime, endTime);
                fprintf(file, "SLOT|%s|%s|%s\n", dayToString(timeSlot->day), startTime, endTime);
            }
        }
    }

    fclose(file);
    return true;
}