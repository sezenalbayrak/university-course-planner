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