#include <stdio.h>
#include <string.h>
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

/*Dosya satır satır okunur ve katalog yeniden oluturulur. */
bool loadCatalogue(Catalogue *catalogue, const char *path) {
    FILE *file = fopen(path, "r");

    if (file == NULL) {
    return false;
    }

    catalogue->courseCount = 0;
    Course *currentCourse = NULL;
    Group *currentGroup = NULL;

    char line[256]; /* Her okunan satırın geçici olarak duracağı kutu. */

    while (fgets(line, sizeof(line), file) != NULL) { /* fgets, dosyadan bir satır okuyup line'a yazar. Dosya sonuna gelince NULL döndürür. Döngü dosyadaki her satır için bir kere döner. */
        line[strcspn(line, "\n")] = '\0'; /* Satır sonundaki \0 karakterini siler. */

        if (line[0] == '\0') { /* İlk karakter \0 ise boş satırdır, atlar. */
            continue;
        }

        if (strncmp(line, "COURSE|", 7) == 0) { /* Ders satırı: */
            if (catalogue->courseCount >= MAX_COURSES_IN_CATALOGUE){
                currentCourse = NULL;
                currentGroup = NULL;
                continue;
            }

            Course *course = &catalogue->courses[catalogue->courseCount];

            Course emptyCourse = {0};
            *course = emptyCourse;

            int type;
            int count = sscanf(line, "COURSE|%9[^|]|%39[^|]|%d|%d|%39[^\n]", course->code, course->name, &course->ects, &type, course->teacher);

            if (count < 4){
                currentCourse = NULL;
                currentGroup = NULL;
                continue;
            }

            course->type = type;
            catalogue->courseCount++;
            currentCourse = course;
            currentGroup = NULL;
        } 
        else if (strncmp(line, "PREREQ|", 7) == 0) { /* Ön koşul satırı: */
            if (currentCourse == NULL){
                continue;
            }

            char code[CODE_LENGTH];
            int count = sscanf(line, "PREREQ|%9[^\n]", code);

            if (count == 1){
                addPrerequisite(currentCourse, code);
            }
        } 
        else if (strncmp(line, "GROUP|", 6) == 0) { /* Grup satırı: */
            if (currentCourse == NULL){
                continue;
            }

            if (currentCourse->groupCount >= MAX_GROUPS){
                currentGroup = NULL;
                continue;
            }

            Group *group = &currentCourse->groups[currentCourse->groupCount];

            Group emptyGroup = {0};
            *group = emptyGroup;

            int type;
            int count = sscanf(line, "GROUP|%39[^|]|%d|%d|%d", group->name, &type, &group->quota, &group->stuCount);

            if (count != 4){
                currentGroup = NULL;
                continue;
            }

            group->type = type;
            currentCourse->groupCount++;
            currentGroup = group;
        } 
        else if (strncmp(line, "SLOT|", 5) == 0) { /* Zaman satırı: */
            if (currentGroup == NULL){
                continue;
            }

            if (currentGroup->timeSlotCount >= MAX_SLOTS){
                continue;
            }

            char dayText[4], startText[TIME_TEXT_LENGTH], endText[TIME_TEXT_LENGTH];
            int count = sscanf(line, "SLOT|%3[^|]|%5[^|]|%5[^\n]", dayText, startText, endText);

            if (count != 3){
                continue;
            }

            int dayNumber = dayFromString(dayText);
            int startNumber = parseTime(startText);
            int endNumber = parseTime(endText);

            if ((dayNumber == -1) || (startNumber == -1) || (endNumber == -1)){
                continue;
            }

            TimeSlot *slot = &currentGroup->timeSlots[currentGroup->timeSlotCount];

            slot->day = dayNumber;
            slot->startTime = startNumber;
            slot->endTime = endNumber;

            currentGroup->timeSlotCount++;
        }
    }

    fclose(file);
    return true;
}

/*Dosya satır satır okunur ve öğrenci yeniden oluşturulur. */
bool loadStudent(Student *student, const char *path) {
    FILE *file = fopen(path, "r");

    if (file == NULL) {
    return false;
    }

    Student emptyStudent = {0};
    *student = emptyStudent;

    char line[256]; 

    while (fgets(line, sizeof(line), file) != NULL) { 
        line[strcspn(line, "\n")] = '\0'; 

        if (line[0] == '\0') { 
            continue;
        }

        if (strncmp(line, "STUDENT|", 8) == 0) { 
            sscanf(line, "STUDENT|%d|%29[^|]|%39[^|]|%19[^\n]", &student->id, student->name, student->department, student->semester);
        } 
        else if (strncmp(line, "REG|", 4) == 0) { 
            if (student->registrationCount >= MAX_REGISTERED_COURSES){
                continue;
            }

            Registration *reg = &student->registrations[student->registrationCount];

            int count = sscanf(line, "REG|%9[^|]|%d|%d", reg->courseCode, &reg->lectureGroup, &reg->labGroup);

            if (count == 3){
                student->registrationCount++;
            }
        } 
        else if (strncmp(line, "RECORD|", 7) == 0) { 
            if (student->previousCoursesCount == MAX_TAKEN_COURSES){
                continue;
            }

            AcademicRecord *record = &student->previousCourses[student->previousCoursesCount];

            int count = sscanf(line, "RECORD|%9[^|]|%39[^|]|%d|%lf", record->courseCode, record->courseName, &record->ects, &record->grade);

            if (count == 4){
                student->previousCoursesCount++;
            }
        } 
    }

    fclose(file);
    return true;
}

/* Writes one line for a group of a course: code, name, group name and
   every time slot of the group. */
static void writeGroupLine(FILE *file, const Course *course, const Group *group) {
    fprintf(file, "%-8s %-30s %-12s", course->code, course->name, group->name);
    for (int i = 0; i < group->timeSlotCount; i++){
        char start[TIME_TEXT_LENGTH];
        char end[TIME_TEXT_LENGTH];
        formatTime(group->timeSlots[i].startTime, start);
        formatTime(group->timeSlots[i].endTime, end);
        fprintf(file, " %s %s-%s", dayToString(group->timeSlots[i].day), start, end);
    }
    fprintf(file, "\n");
}

/* Writes the student's weekly timetable as a readable text file:
   a header, then one line per registered group.
   Returns false if the file cannot be opened. */
bool exportTimetable(const Student *s, const Catalogue *catalogue, const char *path) {
    FILE *file = fopen(path, "w");

    if (file == NULL){
        return false;
    }

    fprintf(file, "Weekly timetable - %s (%s)\n", s->name, s->semester);
    fprintf(file, "Registered ECTS: %d / %d\n\n", getRegisteredEcts(s, catalogue), getEctsLimit(s));

    for (int i = 0; i < s->registrationCount; i++){
        const Registration *reg = &s->registrations[i];
        const Course *course = findCourseByCode(catalogue, reg->courseCode);
        if (course == NULL){
            continue;
        }

        writeGroupLine(file, course, &course->groups[reg->lectureGroup]);
        if (reg->labGroup != -1){
            writeGroupLine(file, course, &course->groups[reg->labGroup]);
        }
    }

    fclose(file);
    return true;
}