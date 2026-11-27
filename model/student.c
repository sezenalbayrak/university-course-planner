#include "student.h"
#include <string.h>

double calculateGpa(const Student *s) {
    int totalEcts = 0;
    double weightedTotal = 0.0;

    for (int i = 0; i < s->previousCoursesCount; i++) {
        totalEcts += s->previousCourses[i].ects;
        weightedTotal += (s->previousCourses[i].ects)*(s->previousCourses[i].grade);
    }

    if (totalEcts == 0){
        return 0.0;
    }
    return weightedTotal/totalEcts;
}

/* Returns the maximum ECTS the student can register for, based on GPA.
   New students (no completed courses) get the normal limit. */
int getEctsLimit(const Student *s) {
    if (s->previousCoursesCount == 0){
        return ECTS_LIMIT_NORMAL;
    }

    double gpa = calculateGpa(s); /*s zaten bir adres olduğundan ve calculateGpa de adres istediğinden direkt yazılır. */

    if (gpa >= GPA_THRESHOLD_HIGH) {
        return ECTS_LIMIT_HIGH;
    }
    else if (gpa >= GPA_THRESHOLD_NORMAL) {
        return ECTS_LIMIT_NORMAL;
    }
    else {
        return ECTS_LIMIT_LOW;
    }
}

/*Checks if the student has passed the spesific course or not. */
bool hasPassedCourse(const Student *s, const char *courseCode) {
    for (int i = 0; i < s->previousCoursesCount; i++){
        if ((strcmp(s->previousCourses[i].courseCode, courseCode) == 0) && (s->previousCourses[i].grade >= PASSING_GRADE)) {
            return true;
        }
    }
    return false;
}

/*Checks if a student can get the spesific course based on their previously taken courses. */
bool meetsPrerequisites(const Student *s, const Course *course) {
    for (int i = 0; i < course->prereqCount; i++) {
        if (!(hasPassedCourse(s, course->prereq[i]))) {
            return false;
        }
    }
    return true;
}

/*Returns the total amount of registered ects. */
int getRegisteredEcts(const Student *s, const Catalogue *c) {
    int total = 0;

    for (int i = 0; i < s->registrationCount; i++){
        const Course *course = findCourseByCode(c, s->registrations[i].courseCode);
        if (course != NULL){
            total += course->ects;
        }
    }

    return total;
}

/*Checks if the student is already registered in the spesific course or not. */
bool isRegistered(const Student *s, const char *courseCode) {
    for (int i = 0; i < s->registrationCount; i++){
        if (strcmp(s->registrations[i].courseCode, courseCode) == 0){
            return true;
        }
    }
    return false;
}

/*Checks if a spesific groups capacity is full or not. */
bool isGroupFull(const Group *group) {
    if (group->quota == group->stuCount){
        return true;
    }
    return false;
}

/* Returns the registered course whose groups conflict with newGroup,
   or NULL if there is no conflict. */
const Course *findConflictingCourse(const Student *s, const Catalogue *c, const Group *newGroup) {
    for (int i = 0; i < s->registrationCount; i++){
        const Course *course = findCourseByCode(c, s->registrations[i].courseCode);
        if (course == NULL) {
            continue;
        }

        int lectureNumber = s->registrations[i].lectureGroup;
        const Group *registeredLectureGroup = &course->groups[lectureNumber];

        if (groupsConflict(newGroup, registeredLectureGroup)) {
            return course;
        }

        int labNumber = s->registrations[i].labGroup;
        if (labNumber != -1){
            const Group *registeredLabGroup = &course->groups[labNumber];

            if (groupsConflict(newGroup, registeredLabGroup)) {
                return course;
            }
        }
    }
    return NULL;
}