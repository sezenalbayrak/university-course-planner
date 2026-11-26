#ifndef STUDENT_H
#define STUDENT_H

#include "course.h"

#define MAX_REGISTERED_COURSES 10
#define MAX_TAKEN_COURSES 60
#define CODE_LENGTH 10

/* One course the student is currently registered for.
   Groups are stored as indexes into the course's groups array. */
typedef struct {
    char courseCode[CODE_LENGTH];
    int lectureGroup; /* index into the course's groups array */
    int labGroup; /* -1 if the course has no lab */
} Registration;

/* One course the student completed in a previous semester.
   Grade is on a 4.0 scale (AA = 4.0, BA = 3.5, ...). */
typedef struct {
    char courseCode[10];   /* used for prerequisite checks */
    char courseName[40];   /* shown on the academic history screen */
    int ects;              /* used for GPA calculation */
    double grade;          /* converted to a letter grade for display */
} AcademicRecord;

/* A student with current registrations and academic history */
typedef struct {
    int id;
    char name[30];
    char department[40];
    char semester[20];
    Registration registrations[MAX_REGISTERED_COURSES];
    int registrationCount;
    AcademicRecord previousCourses[MAX_TAKEN_COURSES];
    int previousCoursesCount;
} Student;

/* Returns the student's GPA weighted by ECTS. Returns 0 if no completed courses. */
double calculateGpa(const Student *s);

#endif