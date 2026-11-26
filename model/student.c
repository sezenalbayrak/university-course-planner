#include "student.h"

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