#ifndef STUDENT_H
#define STUDENT_H

#include "course.h"

#define MAX_REGISTERED_COURSES 10
#define MAX_TAKEN_COURSES 60
#define ECTS_LIMIT_HIGH 35
#define ECTS_LIMIT_NORMAL 30
#define ECTS_LIMIT_LOW 25
#define GPA_THRESHOLD_HIGH 3.00
#define GPA_THRESHOLD_NORMAL 2.00
#define PASSING_GRADE 1.00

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
    char courseCode[CODE_LENGTH];   /* used for prerequisite checks */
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

/* Result of all registration checks for one course.
   Each flag is true when that check passes. */
typedef struct {
    bool ectsOk;
    bool quotaOk;
    bool prereqOk;
    bool notDuplicateOk;
    bool groupSelectionOk;
    bool noConflictOk;
    const Course *conflictCourse;
} RegistrationCheck;

/* Returns the student's GPA weighted by ECTS. Returns 0 if no completed courses. */
double calculateGpa(const Student *s);

/*Returns the amount of credits a student can get in a semester based on their GPA. */
int getEctsLimit(const Student *s);

/*Checks if the student has passed the spesific course or not. */
bool hasPassedCourse(const Student *s, const char *courseCode);

/*Checks if a student can get the spesific course based on their previously taken courses. */
bool meetsPrerequisites(const Student *s, const Course *course);

/*Returns the total amount of registered ects. */
int getRegisteredEcts(const Student *s, const Catalogue *c);

/*Checks if the student is already registered in the spesific course or not. */
bool isRegistered(const Student *s, const char *courseCode);

/* Returns the registered course whose groups conflict with newGroup, or NULL if there is no conflict. */
const Course *findConflictingCourse(const Student *s, const Catalogue *catalogue, const Group *newGroup);

/* This function checks every condition to register a class and gets the results to a RegistrationCheck report and returns it. */
RegistrationCheck checkRegistration(const Student *s, const Catalogue *catalogue, const Course *course, int lectureNumber, int labNumber); 

/* Checks if registration is possible based on the report. */
bool canRegister(const RegistrationCheck *report);

/* We are going to add the course to the registration. We need to change the actual information, therefore we are not using const. */
bool registerCourse(Student *s, Catalogue *catalogue, const char *code, int lectureNumber, int labNumber); /* Dersi kayda ekleyeceğiz. Bilgilerin değişmesi gerekiyor, const kullanılmaz. */

/* Dropping a course. */
bool dropCourse(Student *s, Catalogue *catalogue, const char *code); 

/* If the current group selection is not suitable, suggests a different group with the same group type. */
int findAlternativeGroup(const Student *s, const Catalogue *catalogue, const Course *course, GroupType groupType, int currentGroupNumber, int suggestedGroupNumber);

/* Returns the letter grade for a numeric grade on the 4.00 scale
   (4.00 = AA, 3.50 = BA, ... 0.00 = FF). */
const char *gradeToLetter(double grade);

#endif