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

/* Bir text file'ına öğrenciyi kaydeder. */
bool saveStudent(const Student *s, const char *path) {
    FILE *file = fopen(path, "w");

    if (file == NULL) {
    return false;
    }

    fprintf(file, "\n");
    fprintf(file, "STUDENT|%d|%s|%s|%s\n", s->id, s->name, s->department, s->semester);

    for (int i = 0; i < s->registrationCount; i++){
        const Registration *registration = &s->registrations[i];
        fprintf(file, "REG|%s|%d|%d\n", registration->courseCode, registration->lectureGroup, registration->labGroup);
    }

    for (int j = 0; j < s->previousCoursesCount; j++){
        const AcademicRecord *record = &s->previousCourses[j];
        fprintf(file, "RECORD|%s|%s|%d|%.2f\n", record->courseCode, record->courseName, record->ects, record->grade);
    }

    fclose(file);
    return true;
}